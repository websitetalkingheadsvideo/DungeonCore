"""Loincloth = faces near proxy that are the frontmost hit from -Y camera."""
import bpy
import bmesh
import json
import math
from mathutils import Vector
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v31.json"
PROXY_NAME = "_GolumnLoinProxy"
VIEW = r"e:/Dungeon Core/tmp/golumn-loin-v31-view.png"

for name in (PROXY_NAME,):
    ob = bpy.data.objects.get(name)
    if ob:
        bpy.data.objects.remove(ob, do_unlink=True)
me = bpy.data.meshes.get(PROXY_NAME)
if me:
    bpy.data.meshes.remove(me)

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")
for p in obj.data.polygons:
    p.material_index = 0

mw = obj.matrix_world
bbox = [mw @ Vector(c) for c in obj.bound_box]
cx = sum(v.x for v in bbox) / 8.0
cy = sum(v.y for v in bbox) / 8.0
minz = min(v.z for v in bbox)
height = max(v.z for v in bbox) - minz
width = max(v.x for v in bbox) - min(v.x for v in bbox)
depth = max(v.y for v in bbox) - min(v.y for v in bbox)
miny = min(v.y for v in bbox)

tip_y = -0.116
tip_z = 0.306
waist_z = 0.455
flap_top_z = 0.435
flap_half_w = width * 0.095
belt_radius_x = width * 0.145
belt_radius_y = depth * 0.17

verts = []
faces = []
rows, cols = 16, 12
for iz in range(rows):
    t = iz / (rows - 1)
    z = tip_z + (flap_top_z - tip_z) * t
    half = flap_half_w * (0.30 + 0.70 * t)
    y = tip_y + (-0.055 - tip_y) * t
    for ix in range(cols):
        u = ix / (cols - 1)
        x = cx - half + 2.0 * half * u
        if t < 0.22:
            x = cx + (x - cx) * (0.35 + 2.95 * t)
        verts.append((x, y, z))


def vid(iz, ix):
    return iz * cols + ix


for iz in range(rows - 1):
    for ix in range(cols - 1):
        a = vid(iz, ix)
        b = vid(iz, ix + 1)
        c = vid(iz + 1, ix + 1)
        d = vid(iz + 1, ix)
        faces.append((a, b, c, d))

base = len(verts)
segs = 56
belt_h = 0.04
for i in range(segs):
    ang = -math.pi * 0.20 + (math.pi * 1.40) * (i / (segs - 1))
    x = cx + math.sin(ang) * belt_radius_x
    y = cy - math.cos(ang) * belt_radius_y * 0.90 - depth * 0.015
    verts.append((x, y, waist_z - belt_h * 0.5))
    verts.append((x, y, waist_z + belt_h * 0.5))
for i in range(segs - 1):
    a = base + i * 2
    b = base + i * 2 + 1
    c = base + (i + 1) * 2 + 1
    d = base + (i + 1) * 2
    faces.append((a, b, c, d))

# hip drapes
for side in (-1.0, 1.0):
    sbase = len(verts)
    for iz in range(7):
        t = iz / 6.0
        z = 0.34 + 0.12 * t
        for iy in range(5):
            u = iy / 4.0
            x = cx + side * (width * 0.105 + width * 0.015 * (1.0 - t))
            y = tip_y * 0.55 + (-0.035) * u + depth * 0.015 * t
            verts.append((x, y, z))
    for iz in range(6):
        for iy in range(4):
            a = sbase + iz * 5 + iy
            faces.append((a, a + 1, a + 6, a + 5))

mesh = bpy.data.meshes.new(PROXY_NAME)
mesh.from_pydata(verts, [], faces)
mesh.update()
proxy = bpy.data.objects.new(PROXY_NAME, mesh)
bpy.context.scene.collection.objects.link(proxy)
proxy.hide_render = True
proxy.hide_viewport = True  # don't pollute viewport

pbm = bmesh.new()
pbm.from_mesh(mesh)
pbm.faces.ensure_lookup_table()
pbvh = BVHTree.FromBMesh(pbm)

# Character BVH in world space
cbm = bmesh.new()
cbm.from_mesh(obj.data)
cbm.transform(mw)
cbm.faces.ensure_lookup_table()
cbvh = BVHTree.FromBMesh(cbm)

thresh = 0.018
front_slack = 0.010  # face may sit slightly in front of proxy

loin = set()
# Sample proxy surface densely; keep first character hit if close to sample
samples = []
for f in pbm.faces:
    samples.append(f.calc_center_median())
# also sample verts
for v in pbm.verts:
    samples.append(v.co.copy())

for pt in samples:
    origin = Vector((pt.x, miny - depth, pt.z))
    direction = Vector((0.0, 1.0, 0.0))
    hit = cbvh.ray_cast(origin, direction, depth * 5.0)
    if hit[0] is None:
        continue
    loc, normal, fi, dist = hit
    # Must be near this proxy sample (cloth sheet), not thigh far behind
    if (loc - pt).length > thresh:
        continue
    # Prefer hits at/in front of proxy along Y
    if loc.y > pt.y + front_slack:
        continue
    loin.add(fi)

# Expand one ring only among faces also near proxy AND front-facing
centers = {f.index: f.calc_center_median() for f in cbm.faces}
normals = {f.index: f.normal.copy() for f in cbm.faces}
adj = {}
for e in cbm.edges:
    lf = e.link_faces
    if len(lf) == 2:
        a, b = lf[0].index, lf[1].index
        adj.setdefault(a, []).append(b)
        adj.setdefault(b, []).append(a)

extra = set()
for fi in loin:
    for nj in adj.get(fi, []):
        if nj in loin:
            continue
        c = centers[nj]
        loc, _n, _i, dist = pbvh.find_nearest(c)
        if loc is None or dist > thresh * 1.15:
            continue
        if c.y > loc.y + front_slack:
            continue
        if normals[nj].y > 0.25 and abs(normals[nj].x) < 0.4:
            continue
        extra.add(nj)
loin |= extra

pbm.free()
cbm.free()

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
        bsdf.inputs["Base Color"].default_value = (0.25, 0.09, 0.03, 1.0)
        bsdf.inputs["Metallic"].default_value = 0.0
        bsdf.inputs["Roughness"].default_value = 0.92

while len(obj.material_slots) < 2:
    bpy.ops.object.material_slot_add()
obj.material_slots[0].material = mat_body
obj.material_slots[1].material = mat_loin

bpy.ops.object.mode_set(mode="EDIT")
ebm = bmesh.from_edit_mesh(obj.data)
ebm.faces.ensure_lookup_table()
for f in ebm.faces:
    is_loin = f.index in loin
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(obj.data)
bpy.ops.object.mode_set(mode="OBJECT")

# Capture
import math as _math
from mathutils import Euler

cam = bpy.data.objects.get("Camera.Front")
if cam:
    cam.location = Vector((cx, cy - 1.15, minz + height * 0.40))
    cam.rotation_euler = Euler((_math.radians(90), 0, 0), "XYZ")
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
bpy.context.scene.render.resolution_x = 1280
bpy.context.scene.render.resolution_y = 720
bpy.context.scene.render.image_settings.file_format = "PNG"
bpy.ops.render.opengl(write_still=True)

payload = {"loin": len(loin), "thresh": thresh, "faces": sorted(loin)}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({"loin": len(loin), "thresh": thresh, "view": VIEW}))
