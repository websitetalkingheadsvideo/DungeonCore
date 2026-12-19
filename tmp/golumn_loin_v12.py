import bpy, bmesh, json
from mathutils import Vector
from collections import defaultdict

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r'D:/DungeonCore/Golumn.Fbx', automatic_bone_orientation=True)
obj = max([o for o in bpy.data.objects if o.type=='MESH'], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
mw = obj.matrix_world
src = obj.data

bpy.ops.object.mode_set(mode='EDIT')
bm=bmesh.from_edit_mesh(src)
bm.faces.ensure_lookup_table()
uv_lay=bm.loops.layers.uv.active

# world face centroids + normals
faces_info=[]
for face in bm.faces:
    c=sum((mw@v.co for v in face.verts), Vector())/len(face.verts)
    n=(mw.to_3x3() @ face.normal).normalized()
    faces_info.append((face.index, c, n, face))

xs=[fi[1].x for fi in faces_info]; ys=[fi[1].y for fi in faces_info]; zs=[fi[1].z for fi in faces_info]
cx=(min(xs)+max(xs))*0.5
h=max(zs)-min(zs); w=max(xs)-min(xs); d=max(ys)-min(ys)
minz=min(zs)

# Crotch volume candidates
cands=[]
for idx,c,n,face in faces_info:
    if abs(c.x-cx) > w*0.10: continue
    if not (minz+h*0.18 <= c.z <= minz+h*0.45): continue
    cands.append((idx,c,n,face))

# Bin by (x,z) and keep frontmost (+Y) faces — hanging cloth is the forward sheet
bins=defaultdict(list)
for idx,c,n,face in cands:
    key=(int((c.x-cx)/(w*0.02)), int((c.z-minz)/(h*0.015)))
    bins[key].append((idx,c,n,face))

front_ids=set()
for key, items in bins.items():
    items.sort(key=lambda t: t[1].y, reverse=True)  # max Y first
    # keep top 1-2 frontmost if they are clearly ahead of the rest
    best_y=items[0][1].y
    for idx,c,n,face in items:
        if c.y >= best_y - d*0.04:
            # prefer faces whose normal points somewhat forward (+Y) or down
            if n.y > -0.2 or n.z < -0.15:
                front_ids.add(idx)

# Additionally: grow from lowest front tip faces (cloth tip)
tips=[(idx,c) for idx,c,n,face in cands if idx in front_ids]
if tips:
    tip_z=min(c.z for _,c in tips)
    seed=[idx for idx,c in tips if c.z <= tip_z + h*0.04]

# adjacency grow within front_ids and crotch band, limited steps
adj=defaultdict(set)
for edge in bm.edges:
    linked=edge.link_faces
    if len(linked)==2:
        adj[linked[0].index].add(linked[1].index)
        adj[linked[1].index].add(linked[0].index)

from collections import deque
selected=set(front_ids)
# optional: restrict to connected component containing tip seeds
if tips and seed:
    reach=set()
    q=deque(seed)
    for s in seed: reach.add(s)
    while q:
        cur=q.popleft()
        for nb in adj[cur]:
            if nb in front_ids and nb not in reach:
                # stay in crotch height
                c=faces_info[nb][1]
                if c.z <= minz+h*0.48 and abs(c.x-cx)<=w*0.12:
                    reach.add(nb); q.append(nb)
    selected=reach

# hard exclude knee UV islands
knees=[(0.5906,0.9204),(0.8266,0.5395)]
final=set()
uv_samples=[]
for face in bm.faces:
    if face.index not in selected:
        face.select=False
        continue
    uvs=[loop[uv_lay].uv for loop in face.loops]
    cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
    if any((cu-ku)**2+(cv-kv)**2 < 0.015 for ku,kv in knees):
        face.select=False
        continue
    face.select=True
    final.add(face.index)
    for p in uvs: uv_samples.append((float(p.x),float(p.y)))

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

out_mask=r'e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v12.png'
img=bpy.data.images.new('loin12', width=W, height=H, alpha=False)
pixels=[0.0]*(W*H*4)
for yy in range(H):
    row=H-1-yy
    for xx in range(W):
        i=(yy*W+xx)*4
        val=1.0 if mask[row*W+xx] else 0.0
        pixels[i]=pixels[i+1]=pixels[i+2]=val; pixels[i+3]=1.0
img.pixels=pixels; img.filepath_raw=out_mask; img.file_format='PNG'; img.save()

# separate selected to OBJ for visual check
bpy.ops.mesh.duplicate()
bpy.ops.mesh.separate(type='SELECTED')
bpy.ops.object.mode_set(mode='OBJECT')
cloth=None
for o in bpy.data.objects:
    if o.type=='MESH' and o.name!=obj.name and 'golumn' in o.name.lower():
        cloth=o
if cloth:
    bpy.ops.object.select_all(action='DESELECT')
    cloth.select_set(True); bpy.context.view_layer.objects.active=cloth
    bpy.ops.wm.obj_export(filepath=r'e:/Dungeon Core/tmp/golumn-loin-selected-v12.obj', export_selected_objects=True, export_materials=False)

cells=defaultdict(int)
for u,v in uv_samples:
    cells[(int(u*64),int(v*64))]+=1
top=sorted(cells.items(), key=lambda kv:-kv[1])[:12]

result={
  'front_ids':len(front_ids),'selected':len(final),'filled':filled,
  'top_uv':[{'u':k[0]/64,'v':k[1]/64,'n':n} for k,n in top],
  'mask':out_mask,
  'cloth_verts': len(cloth.data.vertices) if cloth else 0,
}
open(r'e:/Dungeon Core/tmp/golumn-loin-mask-v12.json','w').write(json.dumps(result,indent=2))
print('DONE', result)