import bpy, bmesh, json
from mathutils import Vector
from collections import defaultdict, deque, Counter

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r'D:/DungeonCore/Golumn.Fbx', automatic_bone_orientation=True)
obj = max([o for o in bpy.data.objects if o.type=='MESH'], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
mw = obj.matrix_world
src = obj.data

dom={}
for v in src.vertices:
    best=None; bw=0.0
    for g in v.groups:
        if g.weight>bw:
            bw=g.weight; best=obj.vertex_groups[g.group].name
    dom[v.index]=best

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

xs=[]; ys=[]; zs=[]
for v in src.vertices:
    co=mw@v.co
    xs.append(co.x); ys.append(co.y); zs.append(co.z)
minx,maxx=min(xs),max(xs); miny,maxy=min(ys),max(ys); minz,maxz=min(zs),max(zs)
cx=(minx+maxx)*0.5
h=maxz-minz; w=maxx-minx
z_lo=minz+h*0.25; z_hi=minz+h*0.55

# pick islands: pelvis-dominant (>=0.85), not thigh-dominant, in hip z, mid x, not knee rings
pick=[]
for idx,isl in enumerate(islands):
    cents=[]; uvs=[]; bone_ctr=Counter(); area=0.0
    for fi in isl:
        face=bm.faces[fi]
        area+=face.calc_area()
        cents.append(sum((mw@v.co for v in face.verts), Vector())/len(face.verts))
        for loop in face.loops: uvs.append(loop[uv_lay].uv)
        for v in face.verts: bone_ctr[dom.get(v.index)] += 1
    cavg=sum(cents, Vector())/len(cents)
    if not (z_lo<=cavg.z<=z_hi): continue
    if abs(cavg.x-cx)>w*0.25: continue
    total=sum(bone_ctr.values()) or 1
    pelvis=sum(n for b,n in bone_ctr.items() if b and 'pelvis' in b.lower())/total
    thigh=sum(n for b,n in bone_ctr.items() if b and 'thigh' in b.lower())/total
    cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
    # exclude known knees
    if (cu-0.5906)**2+(cv-0.9204)**2 < 0.02: continue
    if (cu-0.8266)**2+(cv-0.5395)**2 < 0.02: continue
    us=[p.x for p in uvs]; vs=[p.y for p in uvs]
    uw=max(us)-min(us); vh=max(vs)-min(vs)
    aspect=max(uw,vh)/max(1e-6,min(uw,vh))
    iumin=min(us)+0.3*uw; iumax=max(us)-0.3*uw; ivmin=min(vs)+0.3*vh; ivmax=max(vs)-0.3*vh
    inner=sum(1 for p in uvs if iumin<=p.x<=iumax and ivmin<=p.y<=ivmax)/max(1,len(uvs))
    is_ring=(aspect<1.65 and inner<0.22 and uw>0.04 and vh>0.04)
    if is_ring: continue
    if pelvis>=0.85 and thigh<=0.15 and len(isl)>=30:
        pick.append({'id':idx,'n':len(isl),'pelvis':pelvis,'thigh':thigh,'uv':[cu,cv],'c':[cavg.x,cavg.y,cavg.z],'area':area})

pick_ids=set(p['id'] for p in pick)
f2i={}
for idx,isl in enumerate(islands):
    for fi in isl: f2i[fi]=idx

selected=0
for face in bm.faces:
    face.select = f2i.get(face.index) in pick_ids
    if face.select: selected+=1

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

out_mask=r'e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v9.png'
img=bpy.data.images.new('loin9', width=W, height=H, alpha=False)
pixels=[0.0]*(W*H*4)
for yy in range(H):
    row=H-1-yy
    for xx in range(W):
        i=(yy*W+xx)*4
        val=1.0 if mask[row*W+xx] else 0.0
        pixels[i]=pixels[i+1]=pixels[i+2]=val; pixels[i+3]=1.0
img.pixels=pixels; img.filepath_raw=out_mask; img.file_format='PNG'; img.save()

# also render viewport with selected faces red for verification
bpy.ops.object.mode_set(mode='OBJECT')
# create vertex color / material override via face map - simpler: export OBJ of selected
# Save selected-only mesh as obj for inspection
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.duplicate_move()
bpy.ops.mesh.separate(type='SELECTED')
bpy.ops.object.mode_set(mode='OBJECT')
# find new object
cloth_objs=[o for o in bpy.data.objects if o.type=='MESH' and o!=obj and 'golumn' in o.name.lower()]
# after separate, selection is new
new_objs=[o for o in bpy.context.selected_objects if o.type=='MESH']
cloth=None
for o in bpy.data.objects:
    if o.type=='MESH' and o!=obj and len(o.data.vertices)>0:
        # the separated one is usually newest
        cloth=o
# pick smallest non-original with verts matching selected
cands=[o for o in bpy.data.objects if o.type=='MESH' and o.name!=obj.name]
cands.sort(key=lambda o: abs(len(o.data.vertices)-selected*3))
if cands:
    cloth=cands[0]
    bpy.ops.object.select_all(action='DESELECT')
    cloth.select_set(True)
    bpy.context.view_layer.objects.active=cloth
    bpy.ops.wm.obj_export(filepath=r'e:/Dungeon Core/tmp/golumn-loin-selected-v9.obj', export_selected_objects=True, export_materials=False)

result={'pick':pick,'selected':selected,'filled':filled,'mask':out_mask,'cloth_obj': cloth.name if cloth else None, 'cloth_verts': len(cloth.data.vertices) if cloth else 0}
open(r'e:/Dungeon Core/tmp/golumn-loin-mask-v9.json','w').write(json.dumps(result,indent=2))
print('DONE pick', len(pick), 'faces', selected, 'filled', filled)
for p in pick:
    print(p)