import bpy, bmesh, json
from mathutils import Vector
from collections import defaultdict

# clean default
bpy.ops.wm.read_factory_settings(use_empty=True)

fbx = r'D:/DungeonCore/Golumn.Fbx'
bpy.ops.import_scene.fbx(filepath=fbx, automatic_bone_orientation=True)

meshes = [o for o in bpy.data.objects if o.type == 'MESH' and o.data and len(o.data.vertices) > 100]
meshes.sort(key=lambda o: len(o.data.vertices), reverse=True)
info = [{'name':o.name,'verts':len(o.data.vertices),'mats':[m.name if m else None for m in o.data.materials]} for o in meshes[:8]]
if not meshes:
    result={'error':'no meshes','objects':[o.name for o in bpy.data.objects]}
else:
    obj = meshes[0]
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    mw = obj.matrix_world
    src = obj.data
    xs=[]; ys=[]; zs=[]
    for v in src.vertices:
        co = mw @ v.co
        xs.append(co.x); ys.append(co.y); zs.append(co.z)
    minx,maxx=min(xs),max(xs); miny,maxy=min(ys),max(ys); minz,maxz=min(zs),max(zs)
    cx=(minx+maxx)*0.5; cy=(miny+maxy)*0.5
    h=maxz-minz; w=maxx-minx; d=maxy-miny
    z_lo = minz + h*0.18
    z_hi = minz + h*0.48
    x_tol = w*0.18

    bpy.ops.object.mode_set(mode='EDIT')
    bm = bmesh.from_edit_mesh(src)
    bm.faces.ensure_lookup_table()
    uv_lay = bm.loops.layers.uv.active
    selected=0
    uv_samples=[]
    for face in bm.faces:
        cents = [mw @ v.co for v in face.verts]
        c = sum(cents, Vector()) / len(cents)
        ok = (z_lo <= c.z <= z_hi) and (abs(c.x - cx) <= x_tol) and (abs(c.y - cy) <= d*0.35)
        face.select = ok
        if ok:
            selected += 1
            if uv_lay:
                for loop in face.loops:
                    uv = loop[uv_lay].uv
                    uv_samples.append((float(uv.x), float(uv.y)))

    # refine: among selected, keep faces whose average UV is NOT in known knee islands
    # knee UVs ~ (0.59,0.92) and (0.83,0.54)
    knees=[(0.5906,0.9204),(0.8266,0.5395)]
    def near_knee(u,v):
        for ku,kv in knees:
            if (u-ku)**2+(v-kv)**2 < 0.015:
                return True
        return False

    # Second pass: deselect faces whose UV centroid near knees OR too high in atlas y for knee wraps
    deselected_knee=0
    for face in bm.faces:
        if not face.select or not uv_lay:
            continue
        uvs=[loop[uv_lay].uv for loop in face.loops]
        cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
        if near_knee(cu,cv):
            face.select=False
            deselected_knee+=1
            selected-=1

    # Rebuild uv_samples from remaining selection
    uv_samples=[]
    for face in bm.faces:
        if not face.select or not uv_lay:
            continue
        for loop in face.loops:
            uv=loop[uv_lay].uv
            uv_samples.append((float(uv.x), float(uv.y)))

    W=H=2048
    mask = bytearray(W*H)

    def bary(px,py,ax,ay,bx,by,cx,cy):
        v0x,v0y=bx-ax,by-ay; v1x,v1y=cx-ax,cy-ay; v2x,v2y=px-ax,py-ay
        d00=v0x*v0x+v0y*v0y; d01=v0x*v1x+v0y*v1y; d11=v1x*v1x+v1y*v1y
        d20=v2x*v0x+v2y*v0y; d21=v2x*v1x+v2y*v1y
        denom=d00*d11-d01*d01
        if abs(denom)<1e-12: return (-1,-1,-1)
        v=(d11*d20-d01*d21)/denom; w=(d00*d21-d01*d20)/denom; u=1-v-w
        return u,v,w

    filled=0
    for face in bm.faces:
        if not face.select or not uv_lay:
            continue
        uvs=[(loop[uv_lay].uv.x, loop[uv_lay].uv.y) for loop in face.loops]
        for i in range(1,len(uvs)-1):
            tri=[uvs[0],uvs[i],uvs[i+1]]
            us=[p[0] for p in tri]; vs=[p[1] for p in tri]
            min_u,max_u=min(us),max(us); min_v,max_v=min(vs),max(vs)
            x0=max(0,int(min_u*(W-1))-1); x1=min(W-1,int(max_u*(W-1))+1)
            y0=max(0,int((1-max_v)*(H-1))-1); y1=min(H-1,int((1-min_v)*(H-1))+1)
            ax,ay=tri[0]; bx,by=tri[1]; cx,cy=tri[2]
            for yy in range(y0,y1+1):
                for xx in range(x0,x1+1):
                    pu=xx/(W-1); pv=1.0-yy/(H-1)
                    u,v,w=bary(pu,pv,ax,ay,bx,by,cx,cy)
                    if u>=-0.01 and v>=-0.01 and w>=-0.01:
                        mask[yy*W+xx]=255
                        filled+=1

    # write PNG via bpy
    out_mask = r'e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v6.png'
    img = bpy.data.images.new('loin_mask', width=W, height=H, alpha=False)
    pixels=[0.0]*(W*H*4)
    for yy in range(H):
        row=H-1-yy  # blender bottom-left
        for xx in range(W):
            i=(yy*W+xx)*4
            val = 1.0 if mask[row*W+xx] else 0.0
            pixels[i]=pixels[i+1]=pixels[i+2]=val
            pixels[i+3]=1.0
    img.pixels=pixels
    img.filepath_raw=out_mask
    img.file_format='PNG'
    img.save()

    cells=defaultdict(int)
    for u,v in uv_samples:
        cells[(int(u*64), int(v*64))] += 1
    top=sorted(cells.items(), key=lambda kv:-kv[1])[:20]

    bpy.ops.object.mode_set(mode='OBJECT')
    result={
      'meshes': info,
      'mesh': obj.name,
      'selected_faces': selected,
      'deselected_knee': deselected_knee,
      'uv_samples': len(uv_samples),
      'filled': filled,
      'bounds': {'min':[minx,miny,minz],'max':[maxx,maxy,maxz],'h':h},
      'z_band':[z_lo,z_hi],
      'top_uv_cells':[{'gu':k[0],'gv':k[1],'u':k[0]/64,'v':k[1]/64,'n':n} for k,n in top],
      'mask': out_mask,
    }
open(r'e:/Dungeon Core/tmp/golumn-loin-mask-result.json','w').write(json.dumps(result, indent=2))
print('DONE', result.get('selected_faces'), result.get('mask'))