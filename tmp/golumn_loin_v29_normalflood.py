"""Flood from frontmost cloth faces with normal/Y constraints; add belt ring."""
import bpy
import bmesh
import json
from collections import defaultdict
from mathutils import Vector
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v29.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

for p in obj.data.polygons:
    p.material_index = 0

mw = obj.matrix_world
src = obj.data

bm_w = bmesh.new()
bm_w.from_mesh(src)
bm_w.transform(mw)
bm_w.faces.ensure_lookup_table()
bvh = BVHTree.FromBMesh(bm_w)

xs = [v.co.x for v in bm_w.verts]
ys = [v.co.y for v in bm_w.verts]
zs = [v.co.z for v in bm_w.verts]
cx = 0.5 * (min(xs) + max(xs))
cy = 0.5 * (min(ys) + max(ys))
miny = min(ys)
depth = max(ys) - min(ys)
height = max(zs) - min(zs)
minz = min(zs)
width = max(xs) - min(xs)

centers = {f.index: f.calc_center_median() for f in bm_w.faces}
normals = {f.index: f.normal.copy() for f in bm_w.faces}

# Seed = frontmost ray hits in lower center
seeds = set()
for iz in range(100):
    pz = minz + height * 0.22 + (height * 0.14) * ((iz + 0.5) / 100)
    for ix in range(50):
        px = cx - width * 0.05 + (width * 0.10) * ((ix + 0.5) / 50)
        hit = bvh.ray_cast(Vector((px, miny - depth, pz)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit[0] is None:
            continue
        loc, n, fi, _ = hit
        if loc.y <= -0.100 and n.y < -0.7:
            seeds.add(fi)

if not seeds:
    bm_w.free()
    raise RuntimeError("no cloth tip seeds")

# Local adjacency on original mesh
bm_w.free()
bm = bmesh.new()
bm.from_mesh(src)
bm.faces.ensure_lookup_table()
adj = defaultdict(list)
for e in bm.edges:
    lf = e.link_faces
    if len(lf) == 2:
        a, b = lf[0].index, lf[1].index
        adj[a].append(b)
        adj[b].append(a)

# Recompute centers/normals in world from object data
centers = {}
normals = {}
for f in bm.faces:
    # transform center/normal
    c = Vector((0.0, 0.0, 0.0))
    for v in f.verts:
        c += mw @ v.co
    c /= len(f.verts)
    centers[f.index] = c
    normals[f.index] = (mw.to_3x3() @ f.normal).normalized()

seed_ys = [centers[i].y for i in seeds]
seed_zs = [centers[i].z for i in seeds]
front_y = sorted(seed_ys)[len(seed_ys) // 2]
tip_z = min(seed_zs)
waist_z = minz + height * 0.48

grown = set()
stack = list(seeds)
while stack:
    fi = stack.pop()
    if fi in grown:
        continue
    c = centers[fi]
    n = normals[fi]
    # hard bounds
    if c.z > waist_z + height * 0.04:
        continue
    if c.z < tip_z - height * 0.02:
        continue
    if abs(c.x - cx) > width * 0.16:
        continue
    # must stay near front sheet
    if c.y > front_y + depth * 0.06:
        continue
    # flap: strongly front-facing; near waist allow more side-facing
    z_norm = (c.z - tip_z) / max(1e-6, (waist_z - tip_z))
    if z_norm < 0.65:
        if n.y > -0.35:
            continue
    else:
        # belt zone: allow outward normals (side wrap)
        outward = abs(n.x) > 0.35 or n.y < -0.2
        if not outward and n.y > 0.15:
            continue
    grown.add(fi)
    for nj in adj[fi]:
        if nj not in grown:
            stack.append(nj)

# Belt ring: raycast pelvis band, keep faces near outer hull with cloth-like connection
belt_seeds = set()
bm_w2 = bmesh.new()
bm_w2.from_mesh(src)
bm_w2.transform(mw)
bm_w2.faces.ensure_lookup_table()
bvh2 = BVHTree.FromBMesh(bm_w2)
for iz in range(35):
    pz = minz + height * 0.42 + (height * 0.08) * ((iz + 0.5) / 35)
    for ix in range(90):
        px = cx - width * 0.22 + (width * 0.44) * ((ix + 0.5) / 90)
        hit = bvh2.ray_cast(Vector((px, miny - depth, pz)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit[0] is None:
            continue
        loc, n, fi, _ = hit
        c = centers[fi]
        # belt height only
        if not (minz + height * 0.40 <= c.z <= minz + height * 0.52):
            continue
        # front and sides of pelvis — not deep back
        if c.y > cy + depth * 0.05:
            continue
        # prefer front-ish or side normals
        if n.y > 0.5 and abs(n.x) < 0.3:
            continue
        belt_seeds.add(fi)

# Side casts for wrap
for iz in range(40):
    pz = minz + height * 0.40 + (height * 0.10) * ((iz + 0.5) / 40)
    for iy in range(30):
        py = miny + depth * ((iy + 0.5) / 30)
        for ox, direction in (
            (min(xs) - width, Vector((1.0, 0.0, 0.0))),
            (max(xs) + width, Vector((-1.0, 0.0, 0.0))),
        ):
            hit = bvh2.ray_cast(Vector((ox, py, pz)), direction, width * 4.0)
            if hit[0] is None:
                continue
            loc, n, fi, _ = hit
            c = centers[fi]
            if abs(c.x - cx) < width * 0.08:
                continue
            if not (minz + height * 0.38 <= c.z <= minz + height * 0.52):
                continue
            if c.y > cy + depth * 0.08:
                continue
            belt_seeds.add(fi)

bm_w2.free()

# Grow belt only among belt_seeds (don't flood into torso/legs)
belt = set()
stack = list(belt_seeds)
allow_belt = set(belt_seeds)
while stack:
    fi = stack.pop()
    if fi in belt:
        continue
    if fi not in allow_belt:
        continue
    belt.add(fi)
    for nj in adj[fi]:
        if nj in allow_belt and nj not in belt:
            stack.append(nj)

# Merge flap grown with belt if they touch; else union both
loin = set(grown) | set(belt)

# Remove obvious thigh contaminants: faces below flap mid with weak front normal and behind flap front
clean = set()
for fi in loin:
    c = centers[fi]
    n = normals[fi]
    if c.z < (tip_z + waist_z) * 0.5 and n.y > -0.25 and c.y > front_y + depth * 0.03:
        continue
    # reject low lateral thigh slabs
    if c.z < minz + height * 0.34 and abs(c.x - cx) > width * 0.10 and n.y > -0.5:
        continue
    clean.add(fi)

bm.free()

mat_body = bpy.data.materials.get("pbr_material")
if mat_body is None and obj.material_slots:
    mat_body = obj.material_slots[0].material
mat_loin = bpy.data.materials.get("M_Golumn_Loincloth")
if mat_loin is None:
    mat_loin = bpy.data.materials.new("M_Golumn_Loincloth")
    mat_loin.use_nodes = True
if mat_loin.use_nodes:
    bsdf = mat_loin.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (0.30, 0.12, 0.04, 1.0)
        bsdf.inputs["Metallic"].default_value = 0.0
        bsdf.inputs["Roughness"].default_value = 0.9

while len(obj.material_slots) < 2:
    bpy.ops.object.material_slot_add()
obj.material_slots[0].material = mat_body
obj.material_slots[1].material = mat_loin

bpy.ops.object.mode_set(mode="EDIT")
ebm = bmesh.from_edit_mesh(src)
ebm.faces.ensure_lookup_table()
for f in ebm.faces:
    is_loin = f.index in clean
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(src)
bpy.ops.object.mode_set(mode="OBJECT")

payload = {
    "seeds": len(seeds),
    "grown_flap": len(grown),
    "belt": len(belt),
    "clean": len(clean),
    "front_y": front_y,
    "tip_z": tip_z,
    "faces": sorted(clean),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("seeds", "grown_flap", "belt", "clean", "front_y", "tip_z")}))
