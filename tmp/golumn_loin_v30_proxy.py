"""Select loincloth via proximity to a procedural proxy (flap plane + waist belt)."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Matrix, Quaternion
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v30.json"
PROXY_NAME = "_GolumnLoinProxy"

# Clean old proxy
for name in (PROXY_NAME, PROXY_NAME + "_Flap", PROXY_NAME + "_Belt"):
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

# Measured cloth tip ~ y=-0.115, z=0.306; waist ~ z=0.45
tip_y = -0.116
tip_z = 0.306
waist_z = 0.455
flap_top_z = 0.430
flap_half_w = width * 0.09
belt_radius_x = width * 0.14
belt_radius_y = depth * 0.16

# Build proxy mesh: front flap (grid) + belt (torus-like ring of quads)
verts = []
faces = []

# Flap: vertical grid hanging from waist, bowed forward
rows, cols = 14, 10
for iz in range(rows):
    t = iz / (rows - 1)  # 0 at bottom tip, 1 at top
    z = tip_z + (flap_top_z - tip_z) * t
    # width flares toward waist
    half = flap_half_w * (0.35 + 0.65 * t)
    # y: tip more forward, top nearer body
    y = tip_y + ( -0.06 - tip_y) * t
    for ix in range(cols):
        u = ix / (cols - 1)
        x = cx - half + 2.0 * half * u
        # slight V tip
        if t < 0.25:
            x = cx + (x - cx) * (0.4 + 2.4 * t)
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
# Belt ring around pelvis (front 270 deg, skip deep back)
segs = 48
belt_h = 0.035
for i in range(segs):
    ang = -math.pi * 0.15 + (math.pi * 1.3) * (i / (segs - 1))  # front+sides
    x = cx + math.sin(ang) * belt_radius_x
    y = cy - math.cos(ang) * belt_radius_y * 0.85 - depth * 0.02
    verts.append((x, y, waist_z - belt_h * 0.5))
    verts.append((x, y, waist_z + belt_h * 0.5))

for i in range(segs - 1):
    a = base + i * 2
    b = base + i * 2 + 1
    c = base + (i + 1) * 2 + 1
    d = base + (i + 1) * 2
    faces.append((a, b, c, d))

# Side flaps / hip drape — small panels on ±X at hip
for side in (-1.0, 1.0):
    sbase = len(verts)
    for iz in range(6):
        t = iz / 5.0
        z = 0.36 + 0.10 * t
        for iy in range(4):
            u = iy / 3.0
            x = cx + side * (width * 0.10 + width * 0.02 * (1.0 - t))
            y = tip_y * 0.5 + (-0.04) * u + depth * 0.02 * t
            verts.append((x, y, z))
    for iz in range(5):
        for iy in range(3):
            a = sbase + iz * 4 + iy
            b = a + 1
            c = a + 5
            d = a + 4
            faces.append((a, b, c, d))

mesh = bpy.data.meshes.new(PROXY_NAME)
mesh.from_pydata(verts, [], faces)
mesh.update()
proxy = bpy.data.objects.new(PROXY_NAME, mesh)
bpy.context.scene.collection.objects.link(proxy)
proxy.hide_render = True

# BVH of proxy
pbm = bmesh.new()
pbm.from_mesh(mesh)
pbm.faces.ensure_lookup_table()
pbvh = BVHTree.FromBMesh(pbm)

# Threshold: near proxy
thresh = max(0.012, depth * 0.045)

loin = set()
for poly in src.polygons if False else obj.data.polygons:
    # world center
    c = Vector((0.0, 0.0, 0.0))
    for vi in poly.vertices:
        c += mw @ obj.data.vertices[vi].co
    c /= len(poly.vertices)
    # only pelvis region
    if c.z < tip_z - 0.02 or c.z > waist_z + 0.05:
        continue
    if abs(c.x - cx) > width * 0.28:
        continue
    loc, normal, fi, dist = pbvh.find_nearest(c)
    if loc is not None and dist <= thresh:
        loin.add(poly.index)

pbm.free()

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
        bsdf.inputs["Base Color"].default_value = (0.28, 0.11, 0.04, 1.0)
        bsdf.inputs["Metallic"].default_value = 0.0
        bsdf.inputs["Roughness"].default_value = 0.9
# proxy preview material (bright orange) so we can see it
mat_proxy = bpy.data.materials.get("M_LoinProxyVis")
if mat_proxy is None:
    mat_proxy = bpy.data.materials.new("M_LoinProxyVis")
    mat_proxy.use_nodes = True
    bsdf = mat_proxy.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (1.0, 0.4, 0.0, 1.0)
proxy.data.materials.append(mat_proxy)
proxy.hide_viewport = False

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

payload = {
    "loin": len(loin),
    "thresh": thresh,
    "tip_y": tip_y,
    "tip_z": tip_z,
    "waist_z": waist_z,
    "faces": sorted(loin),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({k: payload[k] for k in ("loin", "thresh", "tip_y", "tip_z", "waist_z")}))
