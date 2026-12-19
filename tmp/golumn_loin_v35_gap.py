"""Select loincloth faces by short behind-gap (cloth over body); debug magenta."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Euler
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v35.json"
VIEW = r"e:/Dungeon Core/tmp/golumn-loin-v35-debug.png"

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
GAP_MAX = 0.018  # cloth p50~0.008, thigh p10~0.025


def behind_gap(fi):
    c = centers[fi]
    hit1 = cbvh.ray_cast(Vector((c.x, miny - depth, c.z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit1[0] is None:
        return 999.0
    loc1, _n1, f1, _d1 = hit1
    # If this face isn't the first hit, measure from first hit (still useful) or from face along +Y
    origin = loc1 + Vector((0.0, EPS, 0.0))
    if f1 != fi:
        # cast from just in front of this face along +Y
        origin = Vector((c.x, c.y - EPS, c.z))
        # ensure we start outside: if origin is inside, nudge toward camera
        if origin.y > c.y:
            origin = Vector((c.x, c.y - EPS * 3.0, c.z))
    hit2 = cbvh.ray_cast(origin, Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit2[0] is None:
        return 999.0
    # If we started from first hit and first hit was this face:
    if f1 == fi:
        return (hit2[0] - loc1).length
    # else: distance from face plane along +Y to next hit
    if hit2[2] == fi:
        # hit ourselves; continue once more
        hit3 = cbvh.ray_cast(hit2[0] + Vector((0.0, EPS, 0.0)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit3[0] is None:
            return 999.0
        return (hit3[0] - hit2[0]).length
    return (hit2[0] - c).length


# Candidates in pelvis band
z0, z1 = 0.295, 0.485
loin = set()
gaps = {}
for f in cbm.faces:
    c = centers[f.index]
    if c.z < z0 or c.z > z1:
        continue
    if abs(c.x - cx) > width * 0.28:
        continue
    if c.y > 0.02:
        continue
    g = behind_gap(f.index)
    gaps[f.index] = g
    if g <= GAP_MAX:
        # flap prefers front-facing; belt allows sides
        n = normals[f.index]
        if c.z < 0.425:
            if n.y > 0.25:
                continue
            if abs(c.x - cx) > width * 0.16:
                continue
        else:
            if n.y > 0.65 and abs(n.x) < 0.2:
                continue
        loin.add(f.index)

# Keep largest components that intersect the front flap region (drop tiny noise)
visited = set()
components = []
for fi in loin:
    if fi in visited:
        continue
    stack = [fi]
    comp = set()
    while stack:
        i = stack.pop()
        if i in visited or i not in loin:
            continue
        visited.add(i)
        comp.add(i)
        for nj in adj.get(i, []):
            if nj in loin and nj not in visited:
                stack.append(nj)
    components.append(comp)

components.sort(key=len, reverse=True)

# Prefer components that reach low tip z (the hanging flap)
final = set()
for comp in components:
    zs = [centers[i].z for i in comp]
    ys = [centers[i].y for i in comp]
    if min(zs) > 0.40 and len(comp) < 80:
        continue  # tiny high noise
    # must be reasonably front
    if sorted(ys)[len(ys) // 2] > -0.02 and min(zs) > 0.38:
        continue
    final |= comp
    if len(final) > 2500:
        break

# If tip-reaching component exists, force-include it fully
tip_comps = [c for c in components if min(centers[i].z for i in c) <= 0.33]
for c in tip_comps:
    final |= c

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
    is_loin = f.index in final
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

gap_vals = sorted(gaps[i] for i in final if i in gaps)
payload = {
    "loin_raw": len(loin),
    "final": len(final),
    "components": [len(c) for c in components[:12]],
    "gap_p50": gap_vals[len(gap_vals) // 2] if gap_vals else None,
    "faces": sorted(final),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("loin_raw", "final", "components", "gap_p50")}))
