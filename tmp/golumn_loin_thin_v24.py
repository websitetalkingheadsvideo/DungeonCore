"""Select thin-shell faces (loincloth) via opposing ray gaps; assign brown slot."""
import bpy
import bmesh
import json
from mathutils import Vector
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v24.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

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
h = max(zs) - min(zs)
w = max(xs) - min(xs)
d = max(ys) - min(ys)
minz = min(zs)
miny = min(ys)
maxy = max(ys)

# Waist/hip band only — tighter than previous attempts
x0, x1 = cx - w * 0.10, cx + w * 0.10
z0, z1 = minz + h * 0.28, minz + h * 0.48

nx, nz = 48, 72
gaps = []
hits = []  # (f1, f2, gap)

for iz in range(nz):
    for ix in range(nx):
        px = x0 + (x1 - x0) * ((ix + 0.5) / nx)
        pz = z0 + (z1 - z0) * ((iz + 0.5) / nz)
        r1 = bvh.ray_cast(Vector((px, miny - d, pz)), Vector((0.0, 1.0, 0.0)), d * 4.0)
        r2 = bvh.ray_cast(Vector((px, maxy + d, pz)), Vector((0.0, -1.0, 0.0)), d * 4.0)
        if r1[0] is None or r2[0] is None:
            continue
        loc1, _n1, f1, _d1 = r1
        loc2, _n2, f2, _d2 = r2
        gap = (loc1 - loc2).length
        gaps.append(gap)
        hits.append((f1, f2, gap))

gaps_sorted = sorted(gaps)
p15 = gaps_sorted[int(len(gaps_sorted) * 0.15)] if gaps_sorted else 0.0
p25 = gaps_sorted[int(len(gaps_sorted) * 0.25)] if gaps_sorted else 0.0
p50 = gaps_sorted[int(len(gaps_sorted) * 0.50)] if gaps_sorted else 0.0
thresh = max(0.02, min(p15, d * 0.08))

thin = set()
for f1, f2, gap in hits:
    if gap <= thresh:
        thin.add(f1)
        thin.add(f2)

# Grow once along face adjacency, but only among faces that also have thin-ish local depth
# (re-check: for each neighbor, sample face center gap)
face_cent = {f.index: mw @ f.calc_center_median() for f in bm_w.faces}


def face_gap(fi):
    c = face_cent[fi]
    r1 = bvh.ray_cast(Vector((c.x, miny - d, c.z)), Vector((0.0, 1.0, 0.0)), d * 4.0)
    r2 = bvh.ray_cast(Vector((c.x, maxy + d, c.z)), Vector((0.0, -1.0, 0.0)), d * 4.0)
    if r1[0] is None or r2[0] is None:
        return 999.0
    return (r1[0] - r2[0]).length


# Build adjacency from world bmesh
adj = {f.index: [] for f in bm_w.faces}
for e in bm_w.edges:
    linked = e.link_faces
    if len(linked) == 2:
        a, b = linked[0].index, linked[1].index
        adj[a].append(b)
        adj[b].append(a)

grown = set(thin)
for _ in range(3):
    add = set()
    for fi in grown:
        for nj in adj[fi]:
            if nj in grown:
                continue
            if face_gap(nj) <= thresh * 1.35:
                add.add(nj)
    grown |= add

bm_w.free()

# Ensure materials
mat_body = bpy.data.materials.get("pbr_material")
if mat_body is None and obj.material_slots:
    mat_body = obj.material_slots[0].material
mat_loin = bpy.data.materials.get("M_Golumn_Loincloth")
if mat_loin is None:
    mat_loin = bpy.data.materials.new("M_Golumn_Loincloth")
    mat_loin.use_nodes = True
    bsdf = mat_loin.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (0.22, 0.10, 0.05, 1.0)
        bsdf.inputs["Metallic"].default_value = 0.0
        bsdf.inputs["Roughness"].default_value = 0.85

while len(obj.material_slots) < 2:
    bpy.ops.object.material_slot_add()
obj.material_slots[0].material = mat_body
obj.material_slots[1].material = mat_loin

bpy.ops.object.mode_set(mode="EDIT")
bm = bmesh.from_edit_mesh(src)
bm.faces.ensure_lookup_table()
for f in bm.faces:
    is_loin = f.index in grown
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(src)
bpy.ops.object.mode_set(mode="OBJECT")

payload = {
    "thin_seeds": len(thin),
    "grown": len(grown),
    "thresh": thresh,
    "p15": p15,
    "p25": p25,
    "p50": p50,
    "d": d,
    "faces": sorted(grown),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("thin_seeds", "grown", "thresh", "p15", "p25", "p50", "d")}))
