"""Cloth = short behind-gap AND first-hit from -Y; flood from tip; magenta debug."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Euler
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v36.json"
VIEW = r"e:/Dungeon Core/tmp/golumn-loin-v36-debug.png"
VIEW2 = r"e:/Dungeon Core/tmp/golumn-loin-v36-brown.png"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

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

EPS = depth * 0.002
GAP_SEED = 0.012
GAP_MAX = 0.020


def first_hit(x, z):
    hit = cbvh.ray_cast(Vector((x, miny - depth, z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit[0] is None:
        return None, None, None
    return hit[2], hit[0], hit[1]


def behind_gap_from_hit(loc1):
    hit2 = cbvh.ray_cast(loc1 + Vector((0.0, EPS, 0.0)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit2[0] is None:
        return 999.0
    return (hit2[0] - loc1).length


# Build allow set: first-hit faces in pelvis with short gap
allow = set()
gaps = {}
for iz in range(140):
    pz = 0.295 + 0.195 * ((iz + 0.5) / 140)
    for ix in range(100):
        px = cx - width * 0.24 + width * 0.48 * ((ix + 0.5) / 100)
        fi, loc, nrm = first_hit(px, pz)
        if fi is None:
            continue
        g = behind_gap_from_hit(loc)
        gaps[fi] = min(g, gaps.get(fi, 999.0))
        if g <= GAP_MAX:
            allow.add(fi)

# Side casts for belt wrap — first hit from ±X with short gap along +X/-X continues
for iz in range(50):
    pz = 0.420 + 0.055 * ((iz + 0.5) / 50)
    for iy in range(45):
        py = miny + depth * 0.1 + depth * 0.6 * ((iy + 0.5) / 45)
        for ox, direction in (
            (min(v.x for v in bbox) - width, Vector((1.0, 0.0, 0.0))),
            (max(v.x for v in bbox) + width, Vector((-1.0, 0.0, 0.0))),
        ):
            hit1 = cbvh.ray_cast(Vector((ox, py, pz)), direction, width * 4.0)
            if hit1[0] is None:
                continue
            loc1, n1, fi, _ = hit1
            c = centers[fi]
            if not (0.415 <= c.z <= 0.485):
                continue
            hit2 = cbvh.ray_cast(loc1 + direction * EPS, direction, width * 4.0)
            if hit2[0] is None:
                continue
            g = (hit2[0] - loc1).length
            gaps[fi] = min(g, gaps.get(fi, 999.0))
            if g <= GAP_MAX:
                allow.add(fi)

# Tip seeds: allow faces with very short gap, low z, center x, front normal
seeds = set()
for fi in allow:
    c = centers[fi]
    n = normals[fi]
    g = gaps.get(fi, 999.0)
    if c.z > 0.36:
        continue
    if abs(c.x - cx) > width * 0.10:
        continue
    if n.y > -0.4:
        continue
    if g <= GAP_SEED:
        seeds.add(fi)

if len(seeds) < 10:
    # fallback: lowest allow faces
    ranked = sorted((centers[i].z, centers[i].y, i) for i in allow)
    seeds = {i for _z, _y, i in ranked[:40]}

# Flood within allow, with mild Y guard from seed front
seed_ys = [centers[i].y for i in seeds]
front_y = sorted(seed_ys)[int(len(seed_ys) * 0.9)]

grown = set()
stack = list(seeds)
while stack:
    fi = stack.pop()
    if fi in grown:
        continue
    if fi not in allow:
        continue
    c = centers[fi]
    if c.z > 0.490 or c.z < 0.290:
        continue
    # flap: keep front; belt: allow wrap
    if c.z < 0.425:
        if c.y > front_y + 0.018:
            continue
        if normals[fi].y > 0.2:
            continue
    else:
        if c.y > 0.01:
            continue
    grown.add(fi)
    for nj in adj.get(fi, []):
        if nj not in grown and nj in allow:
            stack.append(nj)

cbm.free()

# Debug magenta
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
    is_loin = f.index in grown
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

# Also write brown preview
bsdf = next(n for n in bpy.data.materials["M_Golumn_Loincloth"].node_tree.nodes if n.type == "BSDF_PRINCIPLED")
bsdf.inputs["Base Color"].default_value = (0.22, 0.08, 0.03, 1.0)
bsdf = next(n for n in bpy.data.materials["pbr_material"].node_tree.nodes if n.type == "BSDF_PRINCIPLED")
bsdf.inputs["Base Color"].default_value = (0.72, 0.70, 0.66, 1.0)
bpy.context.scene.render.filepath = VIEW2
bpy.ops.render.opengl(write_still=True)
# restore magenta for interactive view
bsdf = next(n for n in bpy.data.materials["M_Golumn_Loincloth"].node_tree.nodes if n.type == "BSDF_PRINCIPLED")
bsdf.inputs["Base Color"].default_value = (0.95, 0.05, 0.85, 1.0)
bsdf = next(n for n in bpy.data.materials["pbr_material"].node_tree.nodes if n.type == "BSDF_PRINCIPLED")
bsdf.inputs["Base Color"].default_value = (0.2, 0.85, 0.95, 1.0)

payload = {
    "allow": len(allow),
    "seeds": len(seeds),
    "grown": len(grown),
    "front_y": front_y,
    "faces": sorted(grown),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("allow", "seeds", "grown", "front_y")}))
