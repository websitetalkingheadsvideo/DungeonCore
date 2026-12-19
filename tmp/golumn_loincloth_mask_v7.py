import bpy, bmesh, json
from mathutils import Vector
from collections import defaultdict, deque

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r'D:/DungeonCore/Golumn.Fbx', automatic_bone_orientation=True)

obj = max([o for o in bpy.data.objects if o.type=='MESH'], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
mw = obj.matrix_world
src = obj.data

# bone weight summary
vg_names = [vg.name for vg in obj.vertex_groups]
# find pelvis/hip/spine/thigh related
interesting = [n for n in vg_names if any(k in n.lower() for k in ['pelvis','hip','spine','thigh','leg','cloth','skirt','loin','butt','calf','knee'])]

# For each vertex, dominant bone
dom = {}
for v in src.vertices:
    best=None; bw=0.0
    for g in v.groups:
        if g.weight>bw:
            bw=g.weight; best=obj.vertex_groups[g.group].name
    dom[v.index]=best

from collections import Counter
dom_counts=Counter(dom.values())

bpy.ops.object.mode_set(mode='EDIT')
bm = bmesh.from_edit_mesh(src)
bm.faces.ensure_lookup_table()
bm.verts.ensure_lookup_table()
uv_lay = bm.loops.layers.uv.active

# Build UV islands via face adjacency sharing UV seams loosely: connected faces in mesh that share UV-continuous edges
# Simpler: flood fill mesh faces, but split when UV discontinuity on edge
face_island = {}
islands = []

def uv_of(face):
    return [loop[uv_lay].uv.copy() for loop in face.loops]

# adjacency by mesh edge if UVs match at endpoints
adj = defaultdict(set)
for edge in bm.edges:
    linked = edge.link_faces
    if len(linked)!=2: 
        continue
    f0,f1=linked
    # check UV continuity: for each vert of edge, UV on both faces close
    ok=True
    for v in edge.verts:
        uvs0=[loop[uv_lay].uv for loop in f0.loops if loop.vert==v]
        uvs1=[loop[uv_lay].uv for loop in f1.loops if loop.vert==v]
        if not uvs0 or not uvs1:
            ok=False; break
        if (uvs0[0]-uvs1[0]).length > 1e-4:
            ok=False; break
    if ok:
        adj[f0.index].add(f1.index)
        adj[f1.index].add(f0.index)

visited=set()
for f in bm.faces:
    if f.index in visited: continue
    q=deque([f.index]); visited.add(f.index); isl=[f.index]
    while q:
        cur=q.popleft()
        for nb in adj[cur]:
            if nb not in visited:
                visited.add(nb); q.append(nb); isl.append(nb)
    islands.append(isl)

# score islands in hip Z band
xs=[]; ys=[]; zs=[]
for v in src.vertices:
    co=mw@v.co
    xs.append(co.x); ys.append(co.y); zs.append(co.z)
minx,maxx=min(xs),max(xs); miny,maxy=min(ys),max(ys); minz,maxz=min(zs),max(zs)
cx=(minx+maxx)*0.5; cy=(miny+maxy)*0.5
h=maxz-minz; w=maxx-minx; d=maxy-miny
z_lo=minz+h*0.20; z_hi=minz+h*0.52

def island_stats(isl):
    cents=[]; uvs=[]; area=0.0; bone_ctr=Counter()
    for fi in isl:
        face=bm.faces[fi]
        area += face.calc_area()
        c=sum((mw@v.co for v in face.verts), Vector())/len(face.verts)
        cents.append(c)
        for loop in face.loops:
            uvs.append(loop[uv_lay].uv)
        for v in face.verts:
            bone_ctr[dom.get(v.index)] += 1
    cavg=sum(cents, Vector())/len(cents)
    cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
    # UV bbox aspect / circularity proxy
    us=[p.x for p in uvs]; vs=[p.y for p in uvs]
    uw=max(us)-min(us); vh=max(vs)-min(vs)
    aspect = max(uw,vh)/max(1e-6,min(uw,vh))
    # sample density in UV circle vs bbox - ring islands have hollow center
    # count UV samples in inner 40% of bbox
    umin,umax=min(us),max(us); vmin,vmax=min(vs),max(vs)
    iumin=umin+0.3*uw; iumax=umax-0.3*uw; ivmin=vmin+0.3*vh; ivmax=vmax-0.3*vh
    inner=sum(1 for p in uvs if iumin<=p.x<=iumax and ivmin<=p.y<=ivmax)
    inner_ratio=inner/max(1,len(uvs))
    return {
        'nfaces': len(isl),
        'area': area,
        'c': [cavg.x,cavg.y,cavg.z],
        'uv': [cu,cv],
        'uv_bbox': [uw,vh],
        'aspect': aspect,
        'inner_ratio': inner_ratio,
        'top_bones': bone_ctr.most_common(5),
        'in_z': z_lo<=cavg.z<=z_hi,
        'near_mid_x': abs(cavg.x-cx)<=w*0.25,
        'near_mid_y': abs(cavg.y-cy)<=d*0.45,
    }

scored=[]
for idx,isl in enumerate(islands):
    st=island_stats(isl)
    st['id']=idx
    # candidate cloth: in z band, mid body, NOT ring-like (rings have low inner_ratio and near-square aspect)
    st['is_ring'] = (st['aspect'] < 1.6 and st['inner_ratio'] < 0.25 and st['uv_bbox'][0]>0.04 and st['uv_bbox'][1]>0.04)
    st['candidate'] = st['in_z'] and st['near_mid_x'] and st['near_mid_y'] and not st['is_ring'] and st['nfaces']>=20
    scored.append(st)

cands=[s for s in scored if s['candidate']]
cands.sort(key=lambda s: -s['area'])

# Also list ring islands for verification
rings=[s for s in scored if s['is_ring'] and s['in_z']]

# Select candidate faces only
cand_ids=set(s['id'] for s in cands)
selected_faces=0
for face in bm.faces:
    face.select=False
# map face -> island
f2i={}
for idx,isl in enumerate(islands):
    for fi in isl:
        f2i[fi]=idx
for face in bm.faces:
    iid=f2i.get(face.index)
    if iid in cand_ids:
        face.select=True
        selected_faces+=1

# Rasterize mask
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
        min_u,max_u=min(us),max(us); min_v,max_v=min(vs),max(vs)
        x0=max(0,int(min_u*(W-1))-1); x1=min(W-1,int(max_u*(W-1))+1)
        y0=max(0,int((1-max_v)*(H-1))-1); y1=min(H-1,int((1-min_v)*(H-1))+1)
        ax,ay=tri[0]; bx,by=tri[1]; cx_,cy_=tri[2]
        for yy in range(y0,y1+1):
            for xx in range(x0,x1+1):
                pu=xx/(W-1); pv=1.0-yy/(H-1)
                u,v,w=bary(pu,pv,ax,ay,bx,by,cx_,cy_)
                if u>=-0.01 and v>=-0.01 and w>=-0.01:
                    mask[yy*W+xx]=255
                    filled+=1

out_mask=r'e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v7.png'
img=bpy.data.images.new('loin_mask7', width=W, height=H, alpha=False)
pixels=[0.0]*(W*H*4)
for yy in range(H):
    row=H-1-yy
    for xx in range(W):
        i=(yy*W+xx)*4
        val=1.0 if mask[row*W+xx] else 0.0
        pixels[i]=pixels[i+1]=pixels[i+2]=val; pixels[i+3]=1.0
img.pixels=pixels; img.filepath_raw=out_mask; img.file_format='PNG'; img.save()

# overlay preview on diffuse thumb
pass

bpy.ops.object.mode_set(mode='OBJECT')
result={
  'mesh':obj.name,
  'n_islands':len(islands),
  'n_candidates':len(cands),
  'selected_faces':selected_faces,
  'filled':filled,
  'candidates':[{k:s[k] for k in ['id','nfaces','area','c','uv','aspect','inner_ratio','is_ring','top_bones']} for s in cands[:12]],
  'rings_in_z':[{k:s[k] for k in ['id','nfaces','area','uv','aspect','inner_ratio','top_bones']} for s in rings[:8]],
  'dom_bones_top':dom_counts.most_common(15),
  'interesting_vgs':interesting[:40],
  'mask':out_mask,
}
open(r'e:/Dungeon Core/tmp/golumn-loin-mask-v7.json','w').write(json.dumps(result, indent=2))
print('DONE cands', len(cands), 'faces', selected_faces, 'rings', len(rings))