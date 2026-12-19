import bpy, bmesh, json
from mathutils import Vector
from collections import defaultdict, deque, Counter

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r'D:/DungeonCore/Golumn.Fbx', automatic_bone_orientation=True)
obj = max([o for o in bpy.data.objects if o.type=='MESH'], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
mw = obj.matrix_world
src = obj.data

bpy.ops.object.mode_set(mode='EDIT')
bm=bmesh.from_edit_mesh(src)
bm.faces.ensure_lookup_table(); bm.verts.ensure_lookup_table()
uv_lay=bm.loops.layers.uv.active

adj=defaultdict(set)
for edge in bm.edges:
    linked=edge.link_faces
    if len(linked)!=2: continue
    f0,f1=linked
    ok=True
    for v in edge.verts:
        uvs0=[loop[uv_lay].uv for loop in f0.loops if loop.vert==v]
        uvs1=[loop[uv_lay].uv for loop in f1.loops if loop.vert==v]
        if not uvs0 or not uvs1 or (uvs0[0]-uvs1[0]).length>1e-4:
            ok=False; break
    if ok:
        adj[f0.index].add(f1.index); adj[f1.index].add(f0.index)

visited=set(); islands=[]
for f in bm.faces:
    if f.index in visited: continue
    q=deque([f.index]); visited.add(f.index); isl=[f.index]
    while q:
        cur=q.popleft()
        for nb in adj[cur]:
            if nb not in visited:
                visited.add(nb); q.append(nb); isl.append(nb)
    islands.append(isl)

def island_uv_stats(isl):
    uvs=[]; cents=[]; area=0.0
    for fi in isl:
        face=bm.faces[fi]
        area+=face.calc_area()
        cents.append(sum((mw@v.co for v in face.verts), Vector())/len(face.verts))
        for loop in face.loops: uvs.append(loop[uv_lay].uv)
    cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
    us=[p.x for p in uvs]; vs=[p.y for p in uvs]
    return {
        'cu':cu,'cv':cv,
        'umin':min(us),'umax':max(us),'vmin':min(vs),'vmax':max(vs),
        'uw':max(us)-min(us),'vh':max(vs)-min(vs),
        'c':sum(cents, Vector())/len(cents),
        'n':len(isl),'area':area,
        'uvs':uvs,
    }

# hard-exclude knee islands by UV center
knee_centers=[(0.5906,0.9204),(0.8266,0.5395)]
pick=[]
for idx,isl in enumerate(islands):
    st=island_uv_stats(isl)
    # knee?
    is_knee=False
    for ku,kv in knee_centers:
        if (st['cu']-ku)**2+(st['cv']-kv)**2 < 0.01:
            is_knee=True
    # also exclude if UV bbox tightly covers a knee center and is ring-like
    aspect=max(st['uw'],st['vh'])/max(1e-6,min(st['uw'],st['vh']))
    iumin=st['umin']+0.3*st['uw']; iumax=st['umax']-0.3*st['uw']
    ivmin=st['vmin']+0.3*st['vh']; ivmax=st['vmax']-0.3*st['vh']
    inner=sum(1 for p in st['uvs'] if iumin<=p.x<=iumax and ivmin<=p.y<=ivmax)/max(1,len(st['uvs']))
    is_ring=(aspect<1.7 and inner<0.22 and st['uw']>0.04 and st['vh']>0.04)
    if is_knee or is_ring:
        continue
    # cloth hotspot: UV near (0.14, 0.69) — from geometric between-thighs
    hotspot = (0.08 <= st['cu'] <= 0.20 and 0.62 <= st['cv'] <= 0.78)
    # also the frayed left edge strip and small pelvis-only strips near crotch
    edge_cloth = (st['umax'] < 0.08 or st['umin'] > 0.97) and st['n']>=50
    # island that overlaps hotspot bbox significantly
    overlaps_hot = not (st['umax']<0.08 or st['umin']>0.22 or st['vmax']<0.62 or st['vmin']>0.78)
    # require some faces in world crotch
    c=st['c']
    xs=[ (mw@bm.faces[fi].verts[0].co).x for fi in isl[:1]]
    in_crotch = abs(c.x) < 0.15 and 0.20 < c.z < 0.50
    if (hotspot or (overlaps_hot and in_crotch and st['n']<2500)) and in_crotch:
        pick.append({'id':idx, **{k:st[k] for k in ['cu','cv','umin','umax','vmin','vmax','n','area']}, 'c':[c.x,c.y,c.z], 'aspect':aspect, 'inner':inner})

# If multiple, prefer smaller islands (cloth flaps) over giant skin
pick.sort(key=lambda p: p['n'])
# keep islands with n < 2000 that match
pick=[p for p in pick if p['n'] <= 2000]
# if still empty, loosen
print('pick count', len(pick))
for p in pick:
    print(p)

pick_ids=set(p['id'] for p in pick)
f2i={}
for idx,isl in enumerate(islands):
    for fi in isl: f2i[fi]=idx

selected=0
for face in bm.faces:
    face.select = f2i.get(face.index) in pick_ids
    if face.select: selected += 1

# If pick empty, fall back: faces whose UV in hotspot rect AND not on knee islands
if selected==0:
    for face in bm.faces:
        uvs=[loop[uv_lay].uv for loop in face.loops]
        cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
        ok = (0.08<=cu<=0.22 and 0.62<=cv<=0.78)
        for ku,kv in knee_centers:
            if (cu-ku)**2+(cv-kv)**2<0.015: ok=False
        face.select=ok
        if ok: selected+=1

W=H=2048
mask=bytearray(W*H)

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
    if not face.select: continue
    uvs=[(loop[uv_lay].uv.x, loop[uv_lay].uv.y) for loop in face.loops]
    for i in range(1,len(uvs)-1):
        tri=[uvs[0],uvs[i],uvs[i+1]]
        us=[p[0] for p in tri]; vs=[p[1] for p in tri]
        x0=max(0,int(min(us)*(W-1))-1); x1=min(W-1,int(max(us)*(W-1))+1)
        y0=max(0,int((1-max(vs))*(H-1))-1); y1=min(H-1,int((1-min(vs))*(H-1))+1)
        ax,ay=tri[0]; bx,by=tri[1]; cx_,cy_=tri[2]
        for yy in range(y0,y1+1):
            for xx in range(x0,x1+1):
                pu=xx/(W-1); pv=1.0-yy/(H-1)
                u,v,w=bary(pu,pv,ax,ay,bx,by,cx_,cy_)
                if u>=-0.01 and v>=-0.01 and w>=-0.01:
                    mask[yy*W+xx]=255; filled+=1

# dilate mask slightly
from array import array
m2=bytearray(mask)
for yy in range(1,H-1):
    for xx in range(1,W-1):
        if mask[yy*W+xx]:
            for dy in (-1,0,1):
                for dx in (-1,0,1):
                    m2[(yy+dy)*W+(xx+dx)]=255
mask=m2

out_mask=r'e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v11.png'
img=bpy.data.images.new('loin11', width=W, height=H, alpha=False)
pixels=[0.0]*(W*H*4)
for yy in range(H):
    row=H-1-yy
    for xx in range(W):
        i=(yy*W+xx)*4
        val=1.0 if mask[row*W+xx] else 0.0
        pixels[i]=pixels[i+1]=pixels[i+2]=val; pixels[i+3]=1.0
img.pixels=pixels; img.filepath_raw=out_mask; img.file_format='PNG'; img.save()

bpy.ops.object.mode_set(mode='OBJECT')
result={'pick':[{k:p[k] for k in p if k!='uvs'} for p in pick],'selected':selected,'filled':filled,'mask':out_mask}
open(r'e:/Dungeon Core/tmp/golumn-loin-mask-v11.json','w').write(json.dumps(result,indent=2))
print('DONE', selected, filled, 'islands', len(pick))