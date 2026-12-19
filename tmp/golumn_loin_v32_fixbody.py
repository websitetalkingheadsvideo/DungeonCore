"""Unlink brown atlas from body; clay body + brown loincloth via proxy-front select."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Euler
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v32.json"
PROXY_NAME = "_GolumnLoinProxy"
VIEW = r"e:/Dungeon Core/tmp/golumn-loin-v32-view.png"
ORIG_DIFF = r"D:/DungeonCore/Golumn.fbm/pbr_material_Diffuse.jpg"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

# --- Fix body material: clay, no brown atlas ---
mat_body = bpy.data.materials.get("pbr_material")
if mat_body is None:
    mat_body = bpy.data.materials.new("pbr_material")
    mat_body.use_nodes = True
nt = mat_body.node_tree
bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
# disconnect base color links
for link in list(bsdf.inputs["Base Color"].links):
    nt.links.remove(link)
# Prefer original diffuse if present; else flat clay
img = None
if ORIG_DIFF and __import__("os").path.isfile(ORIG_DIFF):
    img = bpy.data.images.load(ORIG_DIFF, check_existing=True)
tex = next((n for n in nt.nodes if n.type == "TEX_IMAGE"), None)
if img is not None:
    if tex is None:
        tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = img
    nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
else:
    bsdf.inputs["Base Color"].default_value = (0.72, 0.70, 0.66, 1.0)
# kill metallic
if bsdf.inputs.get("Metallic"):
    for link in list(bsdf.inputs["Metallic"].links):
        nt.links.remove(link)
    bsdf.inputs["Metallic"].default_value = 0.0

# --- Loincloth solid brown ---
mat_loin = bpy.data.materials.get("M_Golumn_Loincloth")
if mat_loin is None:
    mat_loin = bpy.data.materials.new("M_Golumn_Loincloth")
    mat_loin.use_nodes = True
lbsdf = next(n for n in mat_loin.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
for link in list(lbsdf.inputs["Base Color"].links):
    mat_loin.node_tree.links.remove(link)
lbsdf.inputs["Base Color"].default_value = (0.22, 0.08, 0.03, 1.0)
lbsdf.inputs["Metallic"].default_value = 0.0
lbsdf.inputs["Roughness"].default_value = 0.9

while len(obj.material_slots) < 2:
    bpy.ops.object.material_slot_add()
obj.material_slots[0].material = mat_body
obj.material_slots[1].material = mat_loin

# --- Rebuild proxy ---
for name in (PROXY_NAME,):
    ob = bpy.data.objects.get(name)
    if ob:
        bpy.data.objects.remove(ob, do_unlink=True)
me = bpy.data.meshes.get(PROXY_NAME)
if me:
    bpy.data.meshes.remove(me)

mw = obj.matrix_world
bbox = [mw @ Vector(c) for c in obj.bound_box]
cx = sum(v.x for v in bbox) / 8.0
cy = sum(v.y for v in bbox) / 8.0
minz = min(v.z for v in bbox)
height = max(v.z for v in bbox) - minz
width = max(v.x for v in bbox) - min(v.x for v in bbox)
depth = max(v.y for v in bbox) - min(v.y for v in bbox)
miny = min(v.y for v in bbox)

tip_y, tip_z = -0.116, 0.306
waist_z, flap_top_z = 0.458, 0.440
flap_half_w = width * 0.10
belt_rx, belt_ry = width * 0.15, depth * 0.18

verts, faces = [], []
rows, cols = 18, 14
for iz in range(rows):
    t = iz / (rows - 1)
    z = tip_z + (flap_top_z - tip_z) * t
    half = flap_half_w * (0.28 + 0.72 * t)
    y = tip_y + (-0.050 - tip_y) * t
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
        a, b = vid(iz, ix), vid(iz, ix + 1)
        c, d = vid(iz + 1, ix + 1), vid(iz + 1, ix)
        faces.append((a, b, c, d))

base = len(verts)
segs = 64
belt_h = 0.045
for i in range(segs):
    ang = -math.pi * 0.22 + (math.pi * 1.44) * (i / (segs - 1))
    x = cx + math.sin(ang) * belt_rx
    y = cy - math.cos(ang) * belt_ry * 0.92 - depth * 0.01
    verts.append((x, y, waist_z - belt_h * 0.5))
    verts.append((x, y, waist_z + belt_h * 0.5))
for i in range(segs - 1):
    a = base + i * 2
    faces.append((a, a + 1, a + 3, a + 2))

for side in (-1.0, 1.0):
    sbase = len(verts)
    for iz in range(8):
        t = iz / 7.0
        z = 0.33 + 0.13 * t
        for iy in range(5):
            u = iy / 4.0
            x = cx + side * (width * 0.11 + width * 0.02 * (1.0 - t))
            y = tip_y * 0.5 + (-0.04) * u + depth * 0.02 * t
            verts.append((x, y, z))
    for iz in range(7):
        for iy in range(4):
            a = sbase + iz * 5 + iy
            faces.append((a, a + 1, a + 6, a + 5))

mesh = bpy.data.meshes.new(PROXY_NAME)
mesh.from_pydata(verts, [], faces)
mesh.update()
proxy = bpy.data.objects.new(PROXY_NAME, mesh)
bpy.context.scene.collection.objects.link(proxy)
proxy.hide_viewport = True
proxy.hide_render = True

pbm = bmesh.new()
pbm.from_mesh(mesh)
pbm.faces.ensure_lookup_table()
pbvh = BVHTree.FromBMesh(pbm)

cbm = bmesh.new()
cbm.from_mesh(obj.data)
cbm.transform(mw)
cbm.faces.ensure_lookup_table()
cbvh = BVHTree.FromBMesh(cbm)

thresh = 0.022
front_slack = 0.012
loin = set()
samples = [f.calc_center_median() for f in pbm.faces] + [v.co.copy() for v in pbm.verts]
# denser: edge midpoints
for e in pbm.edges:
    samples.append(0.5 * (e.verts[0].co + e.verts[1].co))

for pt in samples:
    hit = cbvh.ray_cast(Vector((pt.x, miny - depth, pt.z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit[0] is None:
        continue
    loc, normal, fi, _ = hit
    if (loc - pt).length > thresh:
        continue
    if loc.y > pt.y + front_slack:
        continue
    loin.add(fi)

centers = {f.index: f.calc_center_median() for f in cbm.faces}
normals = {f.index: f.normal.copy() for f in cbm.faces}
adj = {}
for e in cbm.edges:
    lf = e.link_faces
    if len(lf) == 2:
        a, b = lf[0].index, lf[1].index
        adj.setdefault(a, []).append(b)
        adj.setdefault(b, []).append(a)

# grow 2 rings near proxy / front
for _ in range(2):
    extra = set()
    for fi in loin:
        for nj in adj.get(fi, []):
            if nj in loin:
                continue
            c = centers[nj]
            loc, _n, _i, dist = pbvh.find_nearest(c)
            if loc is None or dist > thresh * 1.25:
                continue
            if c.y > loc.y + front_slack:
                continue
            if normals[nj].y > 0.35 and abs(normals[nj].x) < 0.35:
                continue
            extra.add(nj)
    loin |= extra

pbm.free()
cbm.free()

bpy.ops.object.mode_set(mode="EDIT")
ebm = bmesh.from_edit_mesh(obj.data)
ebm.faces.ensure_lookup_table()
for f in ebm.faces:
    is_loin = f.index in loin
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(obj.data)
bpy.ops.object.mode_set(mode="OBJECT")

cam = bpy.data.objects.get("Camera.Front")
if cam:
    cam.location = Vector((cx, cy - 1.15, minz + height * 0.40))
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
bpy.context.scene.render.resolution_x = 1280
bpy.context.scene.render.resolution_y = 720
bpy.context.scene.render.image_settings.file_format = "PNG"
bpy.ops.render.opengl(write_still=True)

payload = {
    "loin": len(loin),
    "body_tex": img.name if img else "flat",
    "faces": sorted(loin),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({"loin": len(loin), "body_tex": payload["body_tex"], "view": VIEW}))
