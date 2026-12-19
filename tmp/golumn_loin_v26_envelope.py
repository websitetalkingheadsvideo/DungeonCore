"""Loincloth = front envelope + hanging tip flood within cloth AABB."""
import bpy
import bmesh
import json
from collections import defaultdict
from mathutils import Vector
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v26.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

for p in obj.data.polygons:
    p.material_index = 0

mw = obj.matrix_world
src = obj.data

bm = bmesh.new()
bm.from_mesh(src)
bm.transform(mw)
bm.faces.ensure_lookup_table()
bm.verts.ensure_lookup_table()
bvh = BVHTree.FromBMesh(bm)

xs = [v.co.x for v in bm.verts]
ys = [v.co.y for v in bm.verts]
zs = [v.co.z for v in bm.verts]
cx = 0.5 * (min(xs) + max(xs))
cy = 0.5 * (min(ys) + max(ys))
minx, maxx = min(xs), max(xs)
miny, maxy = min(ys), max(ys)
minz, maxz = min(zs), max(zs)
h = maxz - minz
w = maxx - minx
d = maxy - miny

# Face centers (world)
centers = {f.index: f.calc_center_median() for f in bm.faces}
normals = {f.index: f.normal.copy() for f in bm.faces}

# Build front envelope: for each (ix, iz) bin, record min-Y hit face from -Y cast
nz, nx = 100, 70
# Flap + waist vertical range
z0 = minz + h * 0.18
z1 = minz + h * 0.52
x0 = cx - w * 0.15
x1 = cx + w * 0.15

envelope = {}  # (ix,iz) -> (y, face_index)
for iz in range(nz):
    for ix in range(nx):
        px = x0 + (x1 - x0) * ((ix + 0.5) / nx)
        pz = z0 + (z1 - z0) * ((iz + 0.5) / nz)
        hit = bvh.ray_cast(Vector((px, miny - d, pz)), Vector((0.0, 1.0, 0.0)), d * 5.0)
        if hit[0] is None:
            continue
        loc, _n, fi, _ = hit
        envelope[(ix, iz)] = (loc.y, fi)

# Frontmost faces from envelope
front_hit_faces = {fi for (_y, fi) in envelope.values()}

# Per-Z-bin: median front Y among center columns — cloth hangs in front of legs
# Legs dominate outer columns; cloth dominates center columns at low Z
center_ix0 = int(nx * 0.35)
center_ix1 = int(nx * 0.65)

# Classify each iz: at low Z (hanging), center front faces are cloth.
# Reject envelope hits whose face center is behind the local front Y of center strip.
front_y_by_iz = {}
for iz in range(nz):
    ys_c = [envelope[(ix, iz)][0] for ix in range(center_ix0, center_ix1) if (ix, iz) in envelope]
    if ys_c:
        front_y_by_iz[iz] = sorted(ys_c)[len(ys_c) // 2]

cloth_from_env = set()
for (ix, iz), (y, fi) in envelope.items():
    fy = front_y_by_iz.get(iz)
    if fy is None:
        continue
    c = centers[fi]
    # Must be near the front skin (not deep into a cavity hit)
    if y > fy + d * 0.04:
        continue
    # Prefer center columns for flap; wider for belt (high iz)
    z_norm = (iz + 0.5) / nz
    half_span = 0.22 if z_norm > 0.55 else 0.14  # wider at belt
    if abs(c.x - cx) > w * half_span:
        # side wrap only near belt height
        if z_norm < 0.50:
            continue
        if abs(c.x - cx) > w * 0.28:
            continue
    cloth_from_env.add(fi)

# Tip seeds: lowest front-hit faces in center
tip = []
for fi in cloth_from_env:
    c = centers[fi]
    if abs(c.x - cx) > w * 0.08:
        continue
    if normals[fi].y > -0.1:
        continue
    tip.append((c.z, c.y, fi))
tip.sort()
if not tip:
    tip = sorted(((centers[fi].z, centers[fi].y, fi) for fi in cloth_from_env), key=lambda t: t[0])
z_tip = tip[0][0]
seeds = {fi for z, y, fi in tip if z <= z_tip + h * 0.04}

# Adjacency
adj = defaultdict(list)
for e in bm.edges:
    lf = e.link_faces
    if len(lf) == 2:
        a, b = lf[0].index, lf[1].index
        adj[a].append(b)
        adj[b].append(a)

# Allowed region: cloth AABB hanging in FRONT of body
# Body front at thigh: approximate as median Y of faces with |x-cx|<w*0.05, z in thigh, that are NOT the absolute front
thigh_ys = []
for f in bm.faces:
    c = centers[f.index]
    if abs(c.x - cx) > w * 0.06:
        continue
    if not (minz + h * 0.22 <= c.z <= minz + h * 0.40):
        continue
    thigh_ys.append(c.y)
thigh_ys.sort()
# Body surface ~ 40th percentile Y (not the hanging cloth which is more negative / smaller Y if -Y is front)
# In Blender, camera is at -Y looking +Y, so front cloth has SMALLER y than thighs behind it.
body_y = thigh_ys[int(len(thigh_ys) * 0.55)] if thigh_ys else cy

# Cloth faces should have c.y <= body_y + small slack (in front or on belt surface)
y_limit = body_y + d * 0.03

allow = set()
for fi in cloth_from_env:
    c = centers[fi]
    if c.y <= y_limit + d * 0.05:
        allow.add(fi)

# Also add any face near front envelope with z in belt and wrapping hips
for f in bm.faces:
    c = centers[f.index]
    if not (minz + h * 0.40 <= c.z <= minz + h * 0.52):
        continue
    if abs(c.x - cx) > w * 0.30:
        continue
    # near outer hull: distance to front/side envelope
    # keep if front-facing-ish or side-facing and y not deep back
    if c.y > body_y + d * 0.08:
        continue
    # must be close to an envelope hit Y at similar x,z
    ix = int((c.x - x0) / max(1e-9, (x1 - x0)) * nx)
    iz = int((c.z - z0) / max(1e-9, (z1 - z0)) * nz)
    ix = max(0, min(nx - 1, ix))
    iz = max(0, min(nz - 1, iz))
    near = False
    for dx in (-2, -1, 0, 1, 2):
        for dz in (-2, -1, 0, 1, 2):
            key = (ix + dx, iz + dz)
            if key in envelope and abs(c.y - envelope[key][0]) < d * 0.06:
                near = True
                break
        if near:
            break
    if near:
        allow.add(f.index)

# Flood from seeds within allow
grown = set()
stack = list(seeds & allow) if (seeds & allow) else list(seeds)
# ensure seeds in allow
allow |= seeds
while stack:
    fi = stack.pop()
    if fi in grown:
        continue
    if fi not in allow:
        continue
    c = centers[fi]
    # hard reject: don't go up into torso
    if c.z > minz + h * 0.55:
        continue
    # hard reject: don't go deep into legs below tip much laterally on back
    if c.y > y_limit + d * 0.10:
        continue
    grown.add(fi)
    for nj in adj[fi]:
        if nj not in grown and nj in allow:
            stack.append(nj)

# If flood too small, take cloth_from_env directly filtered
if len(grown) < 80:
    grown = {fi for fi in cloth_from_env if centers[fi].y <= y_limit + d * 0.08 and centers[fi].z <= minz + h * 0.53}

bm.free()

# Materials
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
        bsdf.inputs["Base Color"].default_value = (0.30, 0.12, 0.045, 1.0)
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
    is_loin = f.index in grown
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(src)
bpy.ops.object.mode_set(mode="OBJECT")

payload = {
    "seeds": len(seeds),
    "env": len(cloth_from_env),
    "allow": len(allow),
    "grown": len(grown),
    "body_y": body_y,
    "y_limit": y_limit,
    "d": d,
    "faces": sorted(grown),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("seeds", "env", "allow", "grown", "body_y", "y_limit", "d")}))
