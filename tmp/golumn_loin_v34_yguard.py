"""From clean v32 seeds: Y-guarded flood for flap; separate side-cast belt."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Euler
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v34.json"
VIEW = r"e:/Dungeon Core/tmp/golumn-loin-v34-debug.png"
PREV = r"e:/Dungeon Core/tmp/golumn-loin-faces-v32.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

seeds = set(json.load(open(PREV, encoding="utf-8"))["faces"])

mw = obj.matrix_world
bbox = [mw @ Vector(c) for c in obj.bound_box]
cx = sum(v.x for v in bbox) / 8.0
cy = sum(v.y for v in bbox) / 8.0
minz = min(v.z for v in bbox)
height = max(v.z for v in bbox) - minz
width = max(v.x for v in bbox) - min(v.x for v in bbox)
depth = max(v.y for v in bbox) - min(v.y for v in bbox)
miny = min(v.y for v in bbox)

cbm = bmesh.new()
cbm.from_mesh(obj.data)
cbm.transform(mw)
cbm.faces.ensure_lookup_table()
cbvh = BVHTree.FromBMesh(cbm)
centers = {f.index: f.calc_center_median() for f in cbm.faces}
normals = {f.index: f.normal.copy() for f in cbm.faces}
adj = {}
for e in cbm.edges:
    lf = e.link_faces
    if len(lf) == 2:
        a, b = lf[0].index, lf[1].index
        adj.setdefault(a, []).append(b)
        adj.setdefault(b, []).append(a)

seed_ys = [centers[i].y for i in seeds]
front_y = sorted(seed_ys)[int(len(seed_ys) * 0.85)]  # allow mild wrinkle

grown = set(seeds)
stack = list(seeds)
while stack:
    fi = stack.pop()
    for nj in adj.get(fi, []):
        if nj in grown:
            continue
        c = centers[nj]
        n = normals[nj]
        # flap vertical range only for this flood
        if c.z < 0.295 or c.z > 0.445:
            continue
        if abs(c.x - cx) > width * 0.13:
            continue
        # strict: stay on front sheet
        if c.y > front_y + 0.012:
            continue
        if n.y > -0.20:
            continue
        # must be first hit from camera at this xz (prevents picking thigh through hole when growing sideways into gap)
        hit = cbvh.ray_cast(Vector((c.x, miny - depth, c.z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit[0] is None or hit[2] != nj:
            # allow if first hit already in grown and this face is immediately behind (cloth thickness)
            if hit[0] is None or hit[2] not in grown:
                continue
            if (centers[nj].y - hit[0].y) > 0.02:
                continue
        grown.add(nj)
        stack.append(nj)
        # slowly relax front_y as we find more front wrinkles
        if c.y < front_y:
            pass
        elif c.y <= front_y + 0.012:
            front_y = max(front_y, c.y)

# Fill holes in flap: any front-hit face in flap bbox whose y<=front_y+slack and near grown
flap_fill = set()
for iz in range(90):
    pz = 0.305 + 0.135 * ((iz + 0.5) / 90)
    for ix in range(70):
        px = cx - width * 0.11 + width * 0.22 * ((ix + 0.5) / 70)
        hit = cbvh.ray_cast(Vector((px, miny - depth, pz)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit[0] is None:
            continue
        loc, nrm, fi, _ = hit
        if loc.y > front_y + 0.014:
            continue
        if nrm.y > -0.25:
            continue
        # near existing grown (spatial)
        near = False
        c = centers[fi]
        for g in list(grown)[:]:  # coarse; use grid later if slow
            pass
        # cheaper: adjacency distance BFS capped
        flap_fill.add(fi)

# Keep flap_fill faces only if within 4 hops of grown or already grown
from collections import deque

def within_hops(fi, src, max_hops):
    q = deque([(fi, 0)])
    seen = {fi}
    while q:
        i, d = q.popleft()
        if i in src:
            return True
        if d >= max_hops:
            continue
        for nj in adj.get(i, []):
            if nj not in seen:
                seen.add(nj)
                q.append((nj, d + 1))
    return False

for fi in flap_fill:
    if fi in grown:
        continue
    c = centers[fi]
    if c.y > front_y + 0.014:
        continue
    if within_hops(fi, grown, 6):
        grown.add(fi)

# Belt: ONLY side/front casts at waist Z; require not deep into thigh Y
belt = set()
for iz in range(45):
    pz = 0.430 + 0.040 * ((iz + 0.5) / 45)
    for ix in range(110):
        px = cx - width * 0.22 + width * 0.44 * ((ix + 0.5) / 110)
        hit = cbvh.ray_cast(Vector((px, miny - depth, pz)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit[0] is None:
            continue
        loc, nrm, fi, _ = hit
        c = centers[fi]
        if not (0.425 <= c.z <= 0.475):
            continue
        # belt sits on body surface — allow slightly backer Y than flap
        if c.y > -0.04:
            continue
        if abs(c.x - cx) < width * 0.04 and c.y > front_y + 0.02:
            # center front at belt may be abdomen; keep if connected later
            pass
        belt.add(fi)

for iz in range(40):
    pz = 0.425 + 0.045 * ((iz + 0.5) / 40)
    for iy in range(40):
        py = miny + depth * 0.15 + depth * 0.55 * ((iy + 0.5) / 40)
        for ox, direction in (
            (min(v.x for v in bbox) - width, Vector((1.0, 0.0, 0.0))),
            (max(v.x for v in bbox) + width, Vector((-1.0, 0.0, 0.0))),
        ):
            hit = cbvh.ray_cast(Vector((ox, py, pz)), direction, width * 4.0)
            if hit[0] is None:
                continue
            fi = hit[2]
            c = centers[fi]
            if not (0.42 <= c.z <= 0.48):
                continue
            if abs(c.x - cx) < width * 0.08:
                continue
            if c.y > 0.0:
                continue
            belt.add(fi)

# Connect belt to grown only through belt Z faces (don't path through thighs)
allow = set(grown)
for fi in belt:
    c = centers[fi]
    if 0.420 <= c.z <= 0.480 and c.y <= -0.02:
        allow.add(fi)

merged = set(grown)
stack = [i for i in grown if centers[i].z >= 0.40]
seen_stack = set(stack)
while stack:
    fi = stack.pop()
    for nj in adj.get(fi, []):
        if nj in merged or nj not in allow:
            continue
        c = centers[nj]
        if c.z < 0.415 or c.z > 0.485:
            continue
        if c.y > -0.015:
            continue
        merged.add(nj)
        if nj not in seen_stack:
            seen_stack.add(nj)
            stack.append(nj)

# If belt mostly disconnected, still add belt faces with y very front and z belt
for fi in belt:
    c = centers[fi]
    if c.y <= front_y + 0.025 and 0.430 <= c.z <= 0.475:
        merged.add(fi)

cbm.free()

for mat_name, col in (
    ("pbr_material", (0.2, 0.85, 0.95, 1.0)),
    ("M_Golumn_Loincloth", (0.95, 0.05, 0.85, 1.0)),
):
    m = bpy.data.materials[mat_name]
    nt = m.node_tree
    bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    for link in list(bsdf.inputs["Base Color"].links):
        nt.links.remove(link)
    bsdf.inputs["Base Color"].default_value = col
    bsdf.inputs["Metallic"].default_value = 0.0

while len(obj.material_slots) < 2:
    bpy.ops.object.material_slot_add()
obj.material_slots[0].material = bpy.data.materials["pbr_material"]
obj.material_slots[1].material = bpy.data.materials["M_Golumn_Loincloth"]

bpy.ops.object.mode_set(mode="EDIT")
ebm = bmesh.from_edit_mesh(obj.data)
ebm.faces.ensure_lookup_table()
for f in ebm.faces:
    is_loin = f.index in merged
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(obj.data)
bpy.ops.object.mode_set(mode="OBJECT")

cam = bpy.data.objects["Camera.Front"]
cam.location = Vector((cx, cy - 1.1, minz + height * 0.40))
cam.rotation_euler = Euler((math.radians(90), 0, 0), "XYZ")
cam.data.lens = 85
bpy.context.scene.camera = cam
for a in bpy.context.screen.areas:
    if a.type != "VIEW_3D":
        continue
    for s in a.spaces:
        if s.type != "VIEW_3D":
            continue
        s.shading.type = "MATERIAL"
        s.region_3d.view_perspective = "CAMERA"

bpy.context.scene.render.filepath = VIEW
bpy.ops.render.opengl(write_still=True)

payload = {
    "seeds": len(seeds),
    "grown": len(grown),
    "belt": len(belt),
    "merged": len(merged),
    "front_y": front_y,
    "faces": sorted(merged),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("seeds", "grown", "belt", "merged", "front_y")}))
