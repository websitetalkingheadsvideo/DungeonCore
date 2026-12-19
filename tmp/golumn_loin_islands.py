import bpy, bmesh, json
from mathutils import Vector
from collections import defaultdict, deque, Counter

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r'D:/DungeonCore/Golumn.Fbx', automatic_bone_orientation=True)
obj = max([o for o in bpy.data.objects if o.type=='MESH'], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
mw = obj.matrix_world
src = obj.data

dom = {}
for v in src.vertices:
    best=None; bw=0.0
    for g in v.groups:
        if g.weight>bw:
            bw=g.weight; best=obj.vertex_groups[g.group].name
    dom[v.index]=best

bpy.ops.object.mode_set(mode='EDIT')
bm = bmesh.from_edit_mesh(src)
bm.faces.ensure_lookup_table(); bm.verts.ensure_lookup_table()
uv_lay = bm.loops.layers.uv.active

adj = defaultdict(set)
for edge in bm.edges:
    linked = edge.link_faces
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
cx=(minx+maxx)*0.5; cy=(miny+maxy)*0.5
h=maxz-minz; w=maxx-minx; d=maxy-miny
z_lo=minz+h*0.22; z_hi=minz+h*0.50

rows=[]
for idx,isl in enumerate(islands):
    cents=[]; uvs=[]; area=0.0; bone_ctr=Counter(); nrm=Vector()
    for fi in isl:
        face=bm.faces[fi]
        area += face.calc_area()
        c=sum((mw@v.co for v in face.verts), Vector())/len(face.verts)
        cents.append(c)
        nrm += face.normal
        for loop in face.loops:
            uvs.append(loop[uv_lay].uv)
        for v in face.verts:
            bone_ctr[dom.get(v.index)] += 1
    cavg=sum(cents, Vector())/len(cents)
    if not (z_lo <= cavg.z <= z_hi):
        continue
    if abs(cavg.x-cx) > w*0.30:
        continue
    cu=sum(p.x for p in uvs)/len(uvs); cv=sum(p.y for p in uvs)/len(uvs)
    us=[p.x for p in uvs]; vs=[p.y for p in uvs]
    uw=max(us)-min(us); vh=max(vs)-min(vs)
    aspect=max(uw,vh)/max(1e-6,min(uw,vh))
    iumin=min(us)+0.3*uw; iumax=max(us)-0.3*uw; ivmin=min(vs)+0.3*vh; ivmax=max(vs)-0.3*vh
    inner=sum(1 for p in uvs if iumin<=p.x<=iumax and ivmin<=p.y<=ivmax)
    inner_ratio=inner/max(1,len(uvs))
    is_ring = (aspect < 1.65 and inner_ratio < 0.22 and uw>0.04 and vh>0.04)
    total=sum(bone_ctr.values()) or 1
    pelvis=sum(n for b,n in bone_ctr.items() if b and 'pelvis' in b.lower())
    thigh=sum(n for b,n in bone_ctr.items() if b and 'thigh' in b.lower())
    calf=sum(n for b,n in bone_ctr.items() if b and 'calf' in b.lower())
    spine=sum(n for b,n in bone_ctr.items() if b and 'spine' in b.lower())
    pelvis_r=pelvis/total; thigh_r=thigh/total
    nrm_avg=(nrm/len(isl)).normalized() if len(isl) else Vector()
    rows.append({
        'id':idx,'nfaces':len(isl),'area':round(area,3),
        'c':[round(cavg.x,3),round(cavg.y,3),round(cavg.z,3)],
        'uv':[round(cu,3),round(cv,3)],
        'uw':round(uw,3),'vh':round(vh,3),'aspect':round(aspect,2),
        'inner_ratio':round(inner_ratio,3),'is_ring':is_ring,
        'pelvis_r':round(pelvis_r,3),'thigh_r':round(thigh_r,3),
        'calf_r':round(calf/total,3),'spine_r':round(spine/total,3),
        'ny':round(nrm_avg.y,3),'nz':round(nrm_avg.z,3),
        'top':bone_ctr.most_common(3),
    })

# cloth score: high pelvis, low thigh/calf, not ring, preferably hanging (more extreme y or down-facing nz)
for r in rows:
    score = r['pelvis_r']*3.0 - r['thigh_r']*2.0 - r['calf_r']*2.0 - (1.5 if r['is_ring'] else 0)
    # prefer forward hang: in this mesh y is negative toward backish; check both
    score += abs(r['c'][1]-cy)*5.0  # away from body centerline in depth
    if r['nz'] < -0.2: score += 0.5
    r['score']=round(score,3)

rows.sort(key=lambda r: -r['score'])
open(r'e:/Dungeon Core/tmp/golumn-loin-islands.json','w').write(json.dumps({'z_band':[z_lo,z_hi],'cy':cy,'rows':rows[:40]}, indent=2))
print('rows', len(rows))
for r in rows[:15]:
    print(r['id'], 'sc', r['score'], 'pel', r['pelvis_r'], 'th', r['thigh_r'], 'ring', r['is_ring'], 'uv', r['uv'], 'nf', r['nfaces'], 'c', r['c'])