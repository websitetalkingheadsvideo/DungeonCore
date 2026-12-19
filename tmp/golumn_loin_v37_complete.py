"""Complete loincloth: overlay (short gap) + hanging tips + occluded belt."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Euler
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v37.json"
VIEW = r"e:/Dungeon Core/tmp/golumn-loin-v37-debug.png"
VIEW2 = r"e:/Dungeon Core/tmp/golumn-loin-v37-brown.png"
PREV = r"e:/Dungeon Core/tmp/golumn-loin-faces-v36.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

base = set(json.load(open(PREV, encoding="utf-8"))["faces"])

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
GAP_MAX = 0.020


def first_hit_y(x, z):
    hit = cbvh.ray_cast(Vector((x, miny - depth, z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit[0] is None:
        return None, None
    return hit[2], hit[0]


def gap_at(loc):
    hit2 = cbvh.ray_cast(loc + Vector((0.0, EPS, 0.0)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit2[0] is None:
        return 999.0
    return (hit2[0] - loc).length


def gap_face(fi):
    c = centers[fi]
    fi0, loc0 = first_hit_y(c.x, c.z)
    if fi0 == fi and loc0 is not None:
        return gap_at(loc0)
    # cast from just in front of face
    hit = cbvh.ray_cast(Vector((c.x, c.y - EPS * 4.0, c.z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit[0] is None:
        return 999.0
    if hit[2] != fi:
        # try along face normal from slightly in front
        n = normals[fi]
        origin = c - n.normalized() * (EPS * 4.0)
        hit = cbvh.ray_cast(origin, n.normalized(), depth * 3.0)
        if hit[0] is None or hit[2] != fi:
            return 999.0
        loc = hit[0]
        hit2 = cbvh.ray_cast(loc + n.normalized() * EPS, n.normalized(), depth * 3.0)
        if hit2[0] is None:
            return 999.0
        return (hit2[0] - loc).length
    return gap_at(hit[0])


grown = set(base)
front_y = sorted(centers[i].y for i in base)[int(len(base) * 0.85)]

# --- Pass A: hanging tips / flap perimeter (first-hit, no gap req, near base) ---
hang_cand = set()
for iz in range(100):
    pz = 0.290 + 0.150 * ((iz + 0.5) / 100)
    for ix in range(80):
        px = cx - width * 0.12 + width * 0.24 * ((ix + 0.5) / 80)
        fi, loc = first_hit_y(px, pz)
        if fi is None:
            continue
        c = centers[fi]
        if c.y > front_y + 0.02:
            continue
        if normals[fi].y > 0.15:
            continue
        hang_cand.add(fi)

# add hang candidates within few hops of grown, staying front
from collections import deque


def hops_ok(fi, src, max_hops, pred):
    q = deque([(fi, 0)])
    seen = {fi}
    while q:
        i, d = q.popleft()
        if i in src:
            return True
        if d >= max_hops:
            continue
        for nj in adj.get(i, []):
            if nj in seen:
                continue
            if not pred(nj):
                continue
            seen.add(nj)
            q.append((nj, d + 1))
    return False


def flap_pred(fi):
    c = centers[fi]
    return c.z <= 0.445 and c.y <= front_y + 0.022 and abs(c.x - cx) <= width * 0.14 and normals[fi].y <= 0.25


for fi in hang_cand:
    if fi in grown:
        continue
    if flap_pred(fi) and hops_ok(fi, grown, 8, flap_pred):
        grown.add(fi)

# expand flap by adjacency under flap_pred (fills edges)
stack = list(grown)
seen = set(grown)
while stack:
    fi = stack.pop()
    for nj in adj.get(fi, []):
        if nj in seen:
            continue
        if not flap_pred(nj):
            continue
        # accept if first-hit OR short gap (overlay)
        c = centers[nj]
        fi0, loc0 = first_hit_y(c.x, c.z)
        ok = False
        if fi0 == nj:
            ok = True
        else:
            g = gap_face(nj)
            if g <= GAP_MAX and c.y <= front_y + 0.02:
                ok = True
        if not ok:
            continue
        seen.add(nj)
        grown.add(nj)
        stack.append(nj)

# --- Pass B: belt / waistband (occluded from front) ---
# Grow upward from top of grown into z=0.42-0.48 with short gap, allow side normals
belt = set()
stack = [i for i in grown if centers[i].z >= 0.400]
seen_b = set(stack)
while stack:
    fi = stack.pop()
    for nj in adj.get(fi, []):
        if nj in seen_b:
            continue
        c = centers[nj]
        if c.z < 0.405 or c.z > 0.490:
            continue
        if abs(c.x - cx) > width * 0.26:
            continue
        if c.y > 0.02:
            continue
        g = gap_face(nj)
        # belt flush on body => short gap; reject thigh-scale gaps
        if g > GAP_MAX:
            continue
        if normals[nj].y > 0.7 and abs(normals[nj].x) < 0.25 and abs(c.x - cx) < width * 0.06:
            # pure abdomen front — skip unless very short gap and low
            if g > 0.010:
                continue
        seen_b.add(nj)
        belt.add(nj)
        stack.append(nj)

# Side-cast belt harvest
for iz in range(45):
    pz = 0.420 + 0.055 * ((iz + 0.5) / 45)
    for iy in range(40):
        py = miny + depth * 0.12 + depth * 0.55 * ((iy + 0.5) / 40)
        for ox, direction in (
            (min(v.x for v in bbox) - width, Vector((1.0, 0.0, 0.0))),
            (max(v.x for v in bbox) + width, Vector((-1.0, 0.0, 0.0))),
        ):
            hit1 = cbvh.ray_cast(Vector((ox, py, pz)), direction, width * 4.0)
            if hit1[0] is None:
                continue
            loc1, _n1, fi, _ = hit1
            c = centers[fi]
            if not (0.415 <= c.z <= 0.485):
                continue
            if abs(c.x - cx) < width * 0.07:
                continue
            hit2 = cbvh.ray_cast(loc1 + direction * EPS, direction, width * 4.0)
            if hit2[0] is None:
                continue
            g = (hit2[0] - loc1).length
            if g <= GAP_MAX:
                belt.add(fi)

# Merge belt connected to grown through belt-z
allow = set(grown) | set(belt)
merged = set(grown)
stack = [i for i in grown if centers[i].z >= 0.39]
seen_m = set(stack)
while stack:
    fi = stack.pop()
    for nj in adj.get(fi, []):
        if nj in seen_m or nj not in allow:
            continue
        c = centers[nj]
        if c.z < 0.400 or c.z > 0.490:
            continue
        if c.y > 0.025:
            continue
        seen_m.add(nj)
        merged.add(nj)
        stack.append(nj)

# Add any belt face with short gap near sides even if disconnected
for fi in belt:
    c = centers[fi]
    if abs(c.x - cx) >= width * 0.08 and c.y <= 0.0 and gap_face(fi) <= GAP_MAX:
        merged.add(fi)

cbm.free()

# Materials debug + brown shots
def set_cols(body, loin):
    for mat_name, col in (("pbr_material", body), ("M_Golumn_Loincloth", loin)):
        m = bpy.data.materials[mat_name]
        bsdf = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        for link in list(bsdf.inputs["Base Color"].links):
            m.node_tree.links.remove(link)
        bsdf.inputs["Base Color"].default_value = col
        bsdf.inputs["Metallic"].default_value = 0.0


set_cols((0.2, 0.85, 0.95, 1.0), (0.95, 0.05, 0.85, 1.0))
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
set_cols((0.72, 0.70, 0.66, 1.0), (0.22, 0.08, 0.03, 1.0))
bpy.context.scene.render.filepath = VIEW2
bpy.ops.render.opengl(write_still=True)
set_cols((0.2, 0.85, 0.95, 1.0), (0.95, 0.05, 0.85, 1.0))

payload = {
    "base": len(base),
    "grown_flap": len(grown),
    "belt": len(belt),
    "merged": len(merged),
    "faces": sorted(merged),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("base", "grown_flap", "belt", "merged")}))
