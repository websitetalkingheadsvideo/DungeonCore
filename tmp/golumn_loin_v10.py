import bpy, bmesh, json
from mathutils import Vector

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

xs=[]; ys=[]; zs=[]
for v in src.vertices:
    co=mw@v.co
    xs.append(co.x); ys.append(co.y); zs.append(co.z)
cx=(min(xs)+max(xs))*0.5; cy=(min(ys)+max(ys))*0.5
h=max(zs)-min(zs); w=max(xs)-min(xs); d=max(ys)-min(ys)
minz=min(zs)

# hanging flap: between thighs, lower than waist, forward of body center
# thigh gap: |x| small, z mid-low, y toward front (max y side of this mesh is 0.036)
selected=0
uvs_all=[]
for face in bm.faces:
    c=sum((mw@v.co for v in face.verts), Vector())/len(face.verts)
    # between legs in X
    if abs(c.x-cx) > w*0.12:
        face.select=False; continue
    # hanging height: below pelvis crest, above knees
    if not (minz+h*0.22 <= c.z <= minz+h*0.42):
        face.select=False; continue
    # forward of mid-depth (toward +Y for this import)
    if c.y < cy + d*0.05:
        face.select=False; continue
    # exclude knee UV rings
    uvs=[loop[uv_lay].uv for loop in face.loops]
    cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
    if (cu-0.5906)**2+(cv-0.9204)**2 < 0.018 or (cu-0.8266)**2+(cv-0.5395)**2 < 0.018:
        face.select=False; continue
    face.select=True
    selected+=1
    for p in uvs: uvs_all.append((float(p.x),float(p.y)))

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

out_mask=r'e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v10.png'
img=bpy.data.images.new('loin10', width=W, height=H, alpha=False)
pixels=[0.0]*(W*H*4)
for yy in range(H):
    row=H-1-yy
    for xx in range(W):
        i=(yy*W+xx)*4
        val=1.0 if mask[row*W+xx] else 0.0
        pixels[i]=pixels[i+1]=pixels[i+2]=val; pixels[i+3]=1.0
img.pixels=pixels; img.filepath_raw=out_mask; img.file_format='PNG'; img.save()

from collections import defaultdict
cells=defaultdict(int)
for u,v in uvs_all:
    cells[(int(u*64),int(v*64))]+=1
top=sorted(cells.items(), key=lambda kv:-kv[1])[:15]

# Try both +Y and -Y front; also write alternate mask for -Y
# Count how many faces on +Y side vs -Y side in the z/x band
pos_y=0; neg_y=0
for face in bm.faces:
    c=sum((mw@v.co for v in face.verts), Vector())/len(face.verts)
    if abs(c.x-cx)>w*0.12: continue
    if not (minz+h*0.22 <= c.z <= minz+h*0.42): continue
    if c.y >= cy: pos_y+=1
    else: neg_y+=1

bpy.ops.object.mode_set(mode='OBJECT')
result={'selected':selected,'filled':filled,'top_uv':[{'u':k[0]/64,'v':k[1]/64,'n':n} for k,n in top],'pos_y':pos_y,'neg_y':neg_y,'cy':cy,'mask':out_mask}
open(r'e:/Dungeon Core/tmp/golumn-loin-mask-v10.json','w').write(json.dumps(result,indent=2))
print('DONE', result)