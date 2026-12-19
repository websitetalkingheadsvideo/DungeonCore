"""Assign Leather only to loincloth faces; rebuild worn-leather shader."""
import bpy
import bmesh
import json
import math
from mathutils import Vector, Euler
from mathutils.bvhtree import BVHTree

OUT = r"e:/Dungeon Core/tmp/golumn-leather-faces-v42.json"
VIEW = r"e:/Dungeon Core/tmp/golumn-leather-v42.png"
PREV = r"e:/Dungeon Core/tmp/golumn-loin-faces-v40.json"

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

bm = bmesh.new()
bm.from_mesh(obj.data)
bm.transform(mw)
bm.faces.ensure_lookup_table()
bvh = BVHTree.FromBMesh(bm)
centers = {f.index: f.calc_center_median() for f in bm.faces}
normals = {f.index: f.normal.copy() for f in bm.faces}
EPS = depth * 0.002
GAP_MAX = 0.018

loin = set(base)

# Flap: first-hit short-gap or hanging tip
for iz in range(120):
    pz = 0.300 + 0.145 * ((iz + 0.5) / 120)
    for ix in range(90):
        px = cx - width * 0.13 + width * 0.26 * ((ix + 0.5) / 90)
        hit = bvh.ray_cast(Vector((px, miny - depth, pz)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit[0] is None:
            continue
        loc, nrm, fi, _ = hit
        c = centers[fi]
        if nrm.y > 0.15:
            continue
        if loc.y > -0.075:
            continue
        hit2 = bvh.ray_cast(loc + Vector((0.0, EPS, 0.0)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        gap = (hit2[0] - loc).length if hit2[0] is not None else 999.0
        hanging = loc.y < -0.100 and c.z <= 0.36
        if gap <= GAP_MAX or hanging:
            loin.add(fi)

# Waistband: first-hit short-gap around pelvis, skip bare hip skin (large gap)
for iz in range(55):
    pz = 0.428 + 0.055 * ((iz + 0.5) / 55)
    for ix in range(130):
        px = cx - width * 0.24 + width * 0.48 * ((ix + 0.5) / 130)
        hit = bvh.ray_cast(Vector((px, miny - depth, pz)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit[0] is None:
            continue
        loc, nrm, fi, _ = hit
        c = centers[fi]
        if not (0.425 <= c.z <= 0.488):
            continue
        if c.y > -0.04:
            continue
        hit2 = bvh.ray_cast(loc + Vector((0.0, EPS, 0.0)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
        if hit2[0] is None:
            continue
        gap = (hit2[0] - loc).length
        if gap <= GAP_MAX:
            loin.add(fi)

# Side wrap
for iz in range(40):
    pz = 0.425 + 0.055 * ((iz + 0.5) / 40)
    for iy in range(36):
        py = miny + depth * 0.12 + depth * 0.50 * ((iy + 0.5) / 36)
        for ox, direction in (
            (min(v.x for v in bbox) - width, Vector((1.0, 0.0, 0.0))),
            (max(v.x for v in bbox) + width, Vector((-1.0, 0.0, 0.0))),
        ):
            hit = bvh.ray_cast(Vector((ox, py, pz)), direction, width * 4.0)
            if hit[0] is None:
                continue
            loc, nrm, fi, _ = hit
            c = centers[fi]
            if not (0.420 <= c.z <= 0.488):
                continue
            if abs(c.x - cx) < width * 0.08:
                continue
            if c.y > 0.01:
                continue
            hit2 = bvh.ray_cast(loc + direction * EPS, direction, width * 4.0)
            if hit2[0] is None:
                continue
            if (hit2[0] - loc).length <= GAP_MAX:
                loin.add(fi)

# Drop obvious thigh faces: first-hit, mid-thigh, large gap, off-center
clean = set()
for fi in loin:
    c = centers[fi]
    n = normals[fi]
    hit = bvh.ray_cast(Vector((c.x, miny - depth, c.z)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    if hit[0] is None:
        clean.add(fi)
        continue
    loc, _n, f0, _ = hit
    first = f0 == fi
    hit2 = bvh.ray_cast(loc + Vector((0.0, EPS, 0.0)), Vector((0.0, 1.0, 0.0)), depth * 5.0)
    gap = (hit2[0] - loc).length if hit2[0] is not None else 999.0
    if first and 0.30 <= c.z <= 0.42 and gap >= 0.025 and abs(c.x - cx) > width * 0.04:
        continue
    if first and c.z < 0.42 and c.y > -0.055 and gap >= 0.022:
        continue
    clean.add(fi)

bm.free()


def ensure_leather():
    mat = bpy.data.materials.get("Leather")
    if mat is None:
        mat = bpy.data.materials.new("Leather")
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()

    out = nt.nodes.new("ShaderNodeOutputMaterial")
    out.location = (700, 0)
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.location = (420, 0)
    bsdf.inputs["Metallic"].default_value = 0.0
    bsdf.inputs["Roughness"].default_value = 0.68
    if "Specular IOR Level" in bsdf.inputs:
        bsdf.inputs["Specular IOR Level"].default_value = 0.35
    elif "Specular" in bsdf.inputs:
        bsdf.inputs["Specular"].default_value = 0.35

    texcoord = nt.nodes.new("ShaderNodeTexCoord")
    texcoord.location = (-700, 0)
    mapping = nt.nodes.new("ShaderNodeMapping")
    mapping.location = (-500, 0)
    mapping.inputs["Scale"].default_value = (18.0, 18.0, 18.0)

    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.location = (-280, 80)
    noise.inputs["Scale"].default_value = 22.0
    noise.inputs["Detail"].default_value = 12.0
    noise.inputs["Roughness"].default_value = 0.55

    voro = nt.nodes.new("ShaderNodeTexVoronoi")
    voro.location = (-280, -160)
    voro.feature = "F1"
    voro.inputs["Scale"].default_value = 48.0

    mix = nt.nodes.new("ShaderNodeMix")
    mix.data_type = "RGBA"
    mix.location = (-40, 40)
    mix.inputs["Factor"].default_value = 0.35

    ramp = nt.nodes.new("ShaderNodeValToRGB")
    ramp.location = (-40, 220)
    ramp.color_ramp.elements[0].position = 0.28
    ramp.color_ramp.elements[0].color = (0.07, 0.028, 0.012, 1.0)
    ramp.color_ramp.elements[1].position = 0.78
    ramp.color_ramp.elements[1].color = (0.20, 0.085, 0.035, 1.0)

    bump = nt.nodes.new("ShaderNodeBump")
    bump.location = (180, -180)
    bump.inputs["Strength"].default_value = 0.28
    bump.inputs["Distance"].default_value = 0.04

    nt.links.new(texcoord.outputs["Object"], mapping.inputs["Vector"])
    nt.links.new(mapping.outputs["Vector"], noise.inputs["Vector"])
    nt.links.new(mapping.outputs["Vector"], voro.inputs["Vector"])
    nt.links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], mix.inputs["A"])
    nt.links.new(voro.outputs["Color"], mix.inputs["B"])
    nt.links.new(mix.outputs["Result"], bsdf.inputs["Base Color"])
    nt.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    return mat


mat_body = bpy.data.materials.get("pbr_material")
mat_leather = ensure_leather()
while len(obj.material_slots) < 2:
    bpy.ops.object.material_slot_add()
obj.material_slots[0].material = mat_body
obj.material_slots[1].material = mat_leather
obj.material_slots[1].name = "Leather"

bpy.ops.object.mode_set(mode="EDIT")
ebm = bmesh.from_edit_mesh(obj.data)
ebm.faces.ensure_lookup_table()
for f in ebm.faces:
    is_loin = f.index in clean
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(obj.data)
bpy.ops.object.mode_set(mode="OBJECT")

# Frame full body + waist
cam = bpy.data.objects["Camera.Front"]
cam.location = Vector((cx, cy - 2.15, minz + height * 0.52))
cam.rotation_euler = Euler((math.radians(90), 0, 0), "XYZ")
cam.data.lens = 50
bpy.context.scene.camera = cam

areas = [a for a in bpy.context.screen.areas if a.type == "VIEW_3D"]
for i, a in enumerate(areas):
    for s in a.spaces:
        if s.type != "VIEW_3D":
            continue
        s.shading.type = "MATERIAL"
        if i == 0:
            s.region_3d.view_perspective = "CAMERA"
        else:
            s.region_3d.view_perspective = "PERSP"
            s.region_3d.view_location = Vector((cx, cy - 0.02, minz + height * 0.40))
            s.region_3d.view_distance = 0.55

bpy.context.scene.render.filepath = VIEW
bpy.context.scene.render.resolution_x = 1280
bpy.context.scene.render.resolution_y = 720
bpy.ops.render.opengl(write_still=True)

payload = {
    "base": len(base),
    "loin": len(clean),
    "faces": sorted(clean),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(json.dumps({"base": len(base), "loin": len(clean)}))
