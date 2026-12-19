"""Seed on hanging cloth tip; flood thin front sheet; assign brown slot."""
import bpy
import bmesh
import json
from mathutils import Vector
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v25.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

# Reset all faces to body slot first
for p in obj.data.polygons:
    p.material_index = 0

mw = obj.matrix_world
imi = mw.inverted()
src = obj.data

bm_w = bmesh.new()
bm_w.from_mesh(src)
bm_w.transform(mw)
bm_w.faces.ensure_lookup_table()
bm_w.verts.ensure_lookup_table()
bvh = BVHTree.FromBMesh(bm_w)

xs = [v.co.x for v in bm_w.verts]
ys = [v.co.y for v in bm_w.verts]
zs = [v.co.z for v in bm_w.verts]
cx = 0.5 * (min(xs) + max(xs))
cy = 0.5 * (min(ys) + max(ys))
h = max(zs) - min(zs)
w = max(xs) - min(xs)
d = max(ys) - min(ys)
minz, maxz = min(zs), max(zs)
miny, maxy = min(ys), max(ys)

# --- Find hanging tip: among faces in center-X, lowest Z with front-facing normal ---
tip_candidates = []
for f in bm_w.faces:
    c = f.calc_center_median()
    if abs(c.x - cx) > w * 0.08:
        continue
    if c.z < minz + h * 0.15 or c.z > minz + h * 0.45:
        continue
    n = f.normal
    # prefer faces pointing toward -Y camera (front)
    if n.y > -0.15:
        continue
    tip_candidates.append((c.z, c.y, f.index, c.copy(), n.copy()))

tip_candidates.sort(key=lambda t: (t[0], t[1]))  # lowest Z, then frontmost Y
if not tip_candidates:
    bm_w.free()
    raise RuntimeError("no tip candidates")

# Take the cluster of lowest faces (tip)
z_cut = tip_candidates[0][0] + h * 0.03
tip_seeds = [t for t in tip_candidates if t[0] <= z_cut][:40]
seed_ids = {t[2] for t in tip_seeds}

# Through-thickness along -Y→+Y from a point slightly in front of face
EPS = max(1e-4, d * 0.002)


def through_thickness(face_index):
    f = bm_w.faces[face_index]
    c = f.calc_center_median()
    # cast from in front of face along +Y (into mesh from camera side)
    origin = Vector((c.x, miny - d * 0.5, c.z))
    direction = Vector((0.0, 1.0, 0.0))
    hit = bvh.ray_cast(origin, direction, d * 5.0)
    if hit[0] is None:
        return 999.0, None
    loc1, _n1, f1, _dist1 = hit
    hit2 = bvh.ray_cast(loc1 + direction * EPS, direction, d * 5.0)
    if hit2[0] is None:
        return 999.0, f1
    loc2, _n2, f2, _dist2 = hit2
    return (loc2 - loc1).length, f1


# Precompute thickness for faces in waist/hip/flap AABB
z0, z1 = minz + h * 0.18, minz + h * 0.55
x0, x1 = cx - w * 0.18, cx + w * 0.18
region = []
for f in bm_w.faces:
    c = f.calc_center_median()
    if x0 <= c.x <= x1 and z0 <= c.z <= z1:
        region.append(f.index)

thick = {}
first_hit = {}
for fi in region:
    th, fh = through_thickness(fi)
    thick[fi] = th
    first_hit[fi] = fh

# Cloth sheet threshold: much thinner than median thigh
th_vals = sorted(thick.values())
p20 = th_vals[int(len(th_vals) * 0.20)] if th_vals else 0.02
p40 = th_vals[int(len(th_vals) * 0.40)] if th_vals else 0.04
cloth_th = max(0.008, min(p20 * 1.1, d * 0.12))

# Adjacency
adj = {f.index: [] for f in bm_w.faces}
for e in bm_w.edges:
    lf = e.link_faces
    if len(lf) == 2:
        a, b = lf[0].index, lf[1].index
        adj[a].append(b)
        adj[b].append(a)

# Flood from tip seeds: stay on thin faces OR front faces that are the first hit from -Y
front_faces = set()
for iz in range(90):
    for ix in range(60):
        px = cx - w * 0.14 + (w * 0.28) * ((ix + 0.5) / 60)
        pz = minz + h * 0.20 + (h * 0.32) * ((iz + 0.5) / 90)
        hit = bvh.ray_cast(Vector((px, miny - d, pz)), Vector((0.0, 1.0, 0.0)), d * 5.0)
        if hit[0] is None:
            continue
        loc, normal, fi, _ = hit
        # keep only if through-thickness is cloth-like OR second hit is close (sheet)
        th = thick.get(fi)
        if th is None:
            th, _ = through_thickness(fi)
            thick[fi] = th
        if th <= cloth_th * 1.8:
            front_faces.add(fi)
        else:
            # still might be cloth over body: check if face normal is front and
            # a short step along -normal stays outside body (hanging in air)
            f = bm_w.faces[fi]
            if f.normal.y < -0.35:
                # measure air gap behind: continue through
                if th <= d * 0.35:
                    # medium: cloth→air→leg often lands here; require first hit center
                    # closer to camera than body centroid band
                    c = f.calc_center_median()
                    if c.y < cy - d * 0.02:
                        front_faces.add(fi)

# Restrict flood to tip-connected component intersecting front_faces / thin
thin_set = {fi for fi, th in thick.items() if th <= cloth_th * 1.8}
allow = thin_set | front_faces | seed_ids

grown = set()
stack = list(seed_ids)
while stack:
    fi = stack.pop()
    if fi in grown:
        continue
    if fi not in allow and fi not in seed_ids:
        continue
    grown.add(fi)
    for nj in adj[fi]:
        if nj in grown:
            continue
        if nj in allow:
            stack.append(nj)
        else:
            # one-ring soft expand if neighbor is thin-ish
            thn = thick.get(nj)
            if thn is None and nj in region:
                thn = thick.get(nj, 999.0)
            if thn is not None and thn <= cloth_th * 2.2:
                stack.append(nj)
                allow.add(nj)

# Also pull in waistband: thin ring around pelvis at higher Z connected via allow expand
# Cast belt band from -Y and +X/-X for side wraps
belt = set()
for iz in range(40):
    for ix in range(80):
        px = cx - w * 0.16 + (w * 0.32) * ((ix + 0.5) / 80)
        pz = minz + h * 0.42 + (h * 0.08) * ((iz + 0.5) / 40)
        for origin_y, direction in (
            (miny - d, Vector((0.0, 1.0, 0.0))),
            (maxy + d, Vector((0.0, -1.0, 0.0))),
        ):
            hit = bvh.ray_cast(Vector((px, origin_y, pz)), direction, d * 5.0)
            if hit[0] is None:
                continue
            _loc, _n, fi, _ = hit
            th = thick.get(fi)
            if th is None:
                th, _ = through_thickness(fi)
                thick[fi] = th
            if th <= cloth_th * 2.0:
                belt.add(fi)

# Side wraps: cast from ±X
for iz in range(50):
    for iy in range(40):
        py = miny + d * ((iy + 0.5) / 40)
        pz = minz + h * 0.35 + (h * 0.15) * ((iz + 0.5) / 50)
        for sx, direction in (
            (min(xs) - w, Vector((1.0, 0.0, 0.0))),
            (max(xs) + w, Vector((-1.0, 0.0, 0.0))),
        ):
            hit = bvh.ray_cast(Vector((sx, py, pz)), direction, w * 4.0)
            if hit[0] is None:
                continue
            _loc, _n, fi, _ = hit
            c = bm_w.faces[fi].calc_center_median()
            if abs(c.x - cx) < w * 0.05:
                continue  # skip center
            th = thick.get(fi)
            if th is None:
                th, _ = through_thickness(fi)
                thick[fi] = th
            if th <= cloth_th * 2.5 and minz + h * 0.32 <= c.z <= minz + h * 0.52:
                belt.add(fi)

# Merge belt faces that touch grown or each other within allow
allow |= belt
stack = list(grown | (belt & allow))
grown = set()
while stack:
    fi = stack.pop()
    if fi in grown:
        continue
    if fi not in allow:
        continue
    grown.add(fi)
    for nj in adj[fi]:
        if nj not in grown and nj in allow:
            stack.append(nj)

bm_w.free()

# Materials
mat_body = bpy.data.materials.get("pbr_material")
if mat_body is None and obj.material_slots:
    mat_body = obj.material_slots[0].material
mat_loin = bpy.data.materials.get("M_Golumn_Loincloth")
if mat_loin is None:
    mat_loin = bpy.data.materials.new("M_Golumn_Loincloth")
    mat_loin.use_nodes = True
bsdf = mat_loin.node_tree.nodes.get("Principled BSDF") if mat_loin.use_nodes else None
if bsdf:
    bsdf.inputs["Base Color"].default_value = (0.28, 0.11, 0.04, 1.0)
    bsdf.inputs["Metallic"].default_value = 0.0
    bsdf.inputs["Roughness"].default_value = 0.9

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
    "seeds": len(seed_ids),
    "grown": len(grown),
    "belt": len(belt),
    "cloth_th": cloth_th,
    "p20": p20,
    "p40": p40,
    "d": d,
    "tip_z": tip_candidates[0][0],
    "faces": sorted(grown),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("seeds", "grown", "belt", "cloth_th", "p20", "p40", "d")}))
