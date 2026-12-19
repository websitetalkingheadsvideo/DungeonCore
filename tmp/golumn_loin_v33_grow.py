"""Grow v32 cloth seeds over front-surface flap + belt; keep cyan/magenta debug."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Euler
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v33.json"
VIEW = r"e:/Dungeon Core/tmp/golumn-loin-v33-debug.png"
PREV = r"e:/Dungeon Core/tmp/golumn-loin-faces-v32.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

prev = json.load(open(PREV, encoding="utf-8"))
seeds = set(prev["faces"])

mw = obj.matrix_world
bbox = [mw @ Vector(c) for c in obj.bound_box]
cx = sum(v.x for v in bbox) / 8.0
cy = sum(v.y for v in bbox) / 8.0
minz = min(v.z for v in bbox)
height = max(v.z for v in bbox) - minz
width = max(v.x for v in bbox) - min(v.x for v in bbox)
depth = max(v.y for v in bbox) - min(v.y for v in bbox)
miny = min(v.y for v in bbox)
tip_z, waist_z = 0.300, 0.470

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

EPS = max(1e-4, depth * 0.0015)


def first_hit_face(x, z):
    hit = cbvh.ray_cast(Vector((x, miny - depth, z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit[0] is None:
        return None, None
    return hit[2], hit[0]


def is_front_surface(fi):
    c = centers[fi]
    fi0, loc0 = first_hit_face(c.x, c.z)
    if fi0 is None:
        return False
    if fi0 == fi:
        return True
    # allow back side of thin cloth: first hit nearby then this face
    hit2 = cbvh.ray_cast(loc0 + Vector((0.0, EPS, 0.0)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit2[0] is not None and hit2[2] == fi and (hit2[0] - loc0).length < depth * 0.08:
        return True
    # if first hit is already selected cloth and this face is very close in Y (same sheet wrinkle)
    if fi0 in grown and abs(c.y - loc0.y) < depth * 0.04 and (c - loc0).length < depth * 0.12:
        return True
    return False


grown = set(seeds)

# Flood with front-surface + bbox constraints
stack = list(seeds)
guard = 0
while stack and guard < 200000:
    guard += 1
    fi = stack.pop()
    for nj in adj.get(fi, []):
        if nj in grown:
            continue
        c = centers[nj]
        if c.z < tip_z - 0.02 or c.z > waist_z + 0.03:
            continue
        if abs(c.x - cx) > width * 0.22:
            continue
        # flap vs belt normal rules
        if c.z < waist_z - 0.04:
            if normals[nj].y > 0.15:
                continue
            if abs(c.x - cx) > width * 0.14 and normals[nj].y > -0.1:
                continue
        else:
            # belt: allow side-facing
            if normals[nj].y > 0.55 and abs(normals[nj].x) < 0.25:
                continue
        if not is_front_surface(nj):
            continue
        grown.add(nj)
        stack.append(nj)

# Extra belt harvest: cast toward belt band from front and sides
belt = set()
for iz in range(40):
    pz = 0.42 + 0.06 * ((iz + 0.5) / 40)
    for ix in range(100):
        px = cx - width * 0.20 + width * 0.40 * ((ix + 0.5) / 100)
        fi0, loc0 = first_hit_face(px, pz)
        if fi0 is None:
            continue
        c = centers[fi0]
        if not (0.41 <= c.z <= 0.48):
            continue
        if c.y > cy + depth * 0.06:
            continue
        # skip pure torso front (too high / inward)
        belt.add(fi0)

for iz in range(40):
    pz = 0.41 + 0.07 * ((iz + 0.5) / 40)
    for iy in range(35):
        py = miny + depth * ((iy + 0.5) / 35)
        for ox, direction in (
            (min(v.x for v in bbox) - width, Vector((1.0, 0.0, 0.0))),
            (max(v.x for v in bbox) + width, Vector((-1.0, 0.0, 0.0))),
        ):
            hit = cbvh.ray_cast(Vector((ox, py, pz)), direction, width * 4.0)
            if hit[0] is None:
                continue
            fi = hit[2]
            c = centers[fi]
            if abs(c.x - cx) < width * 0.07:
                continue
            if not (0.38 <= c.z <= 0.49):
                continue
            if c.y > cy + depth * 0.10:
                continue
            belt.add(fi)

# Merge belt faces that touch grown or form their own front belt component near pelvis
allow = set(grown) | set(belt)
merged = set(grown)
stack = list(grown)
while stack:
    fi = stack.pop()
    for nj in adj.get(fi, []):
        if nj in merged or nj not in allow:
            continue
        c = centers[nj]
        if c.z > waist_z + 0.03:
            continue
        merged.add(nj)
        stack.append(nj)

# Also add isolated belt pieces that are front-surface in belt Z
for fi in belt:
    if fi in merged:
        continue
    c = centers[fi]
    if 0.41 <= c.z <= 0.48 and is_front_surface(fi):
        merged.add(fi)

cbm.free()

# Debug colors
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
    "faces": sorted(merged),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("seeds", "grown", "belt", "merged")}))
