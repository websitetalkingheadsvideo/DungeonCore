"""
Paint loincloth by orthographic front raycast into a waist AABB.
Only hits the frontmost surface in that box → cloth flap + belt in view,
not the thighs behind it.
"""
import bpy
import bmesh
import json
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
from collections import defaultdict

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r"D:/DungeonCore/Golumn.Fbx", automatic_bone_orientation=True)
obj = max([o for o in bpy.data.objects if o.type == "MESH"], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
mw = obj.matrix_world
src = obj.data

# Build BVH in world space
bm = bmesh.new()
bm.from_mesh(src)
bm.transform(mw)
bm.faces.ensure_lookup_table()
bm.verts.ensure_lookup_table()
bvh = BVHTree.FromBMesh(bm, epsilon=0.0)

# World bounds
xs = [v.co.x for v in bm.verts]
ys = [v.co.y for v in bm.verts]
zs = [v.co.z for v in bm.verts]
minx, maxx = min(xs), max(xs)
miny, maxy = min(ys), max(ys)
minz, maxz = min(zs), max(zs)
cx = 0.5 * (minx + maxx)
cy = 0.5 * (miny + maxy)
h = maxz - minz
w = maxx - minx
d = maxy - miny

# Cloth AABB in world: between legs + waist belt, front half of body depth
# Character in this FBX: height on Z, depth on Y
x0 = cx - w * 0.14
x1 = cx + w * 0.14
z0 = minz + h * 0.22  # above knees
z1 = minz + h * 0.52  # through waistband
# Cast from BOTH +Y and -Y so front and back flaps get hit
cast_dirs = [
    (Vector((0, -1, 0)), maxy + d * 0.5),  # from +Y toward -Y
    (Vector((0, 1, 0)), miny - d * 0.5),   # from -Y toward +Y
]

# Map world face index -> original face (same order after transform)
# BMesh faces keep index from mesh
uv_lay_src = src.uv_layers.active

# Collect hit face indices (original mesh indices)
hit_faces = set()
hit_uv_samples = []

# Grid resolution over the AABB front plane
NX, NZ = 160, 200
for direction, y_start in cast_dirs:
    for iz in range(NZ):
        for ix in range(NX):
            px = x0 + (x1 - x0) * ((ix + 0.5) / NX)
            pz = z0 + (z1 - z0) * ((iz + 0.5) / NZ)
            origin = Vector((px, y_start, pz))
            loc, normal, face_i, dist = bvh.ray_cast(origin, direction, d * 3.0)
            if loc is None:
                continue
            # Must land inside cloth AABB (reject glancing thigh hits outside)
            if not (x0 <= loc.x <= x1 and z0 <= loc.z <= z1):
                continue
            # Reject hits that are too deep into the body (inner thigh / crotch tunnel)
            # Front flap should be near the outer Y extent
            y_extent = abs(loc.y - cy)
            if y_extent < d * 0.08:
                # near center depth — might be crotch interior; keep only if normal faces cast
                if normal.dot(-direction) < 0.35:
                    continue
            hit_faces.add(face_i)

# Also add a thin waistband ring via raycasts around the torso at belt height
belt_z0 = minz + h * 0.42
belt_z1 = minz + h * 0.51
NB = 120
for ib in range(NB):
    ang = (ib + 0.5) / NB * 6.28318530718
    # cast inward from outside the body toward center
    radius = max(w, d) * 0.55
    for bz in (belt_z0, 0.5 * (belt_z0 + belt_z1), belt_z1):
        ox = cx + radius * __import__("math").cos(ang)
        oy = cy + radius * __import__("math").sin(ang)
        origin = Vector((ox, oy, bz))
        direction = Vector((cx - ox, cy - oy, 0)).normalized()
        loc, normal, face_i, dist = bvh.ray_cast(origin, direction, radius * 1.2)
        if loc is None:
            continue
        if not (belt_z0 - h * 0.01 <= loc.z <= belt_z1 + h * 0.01):
            continue
        # outer surface only
        radial = Vector((loc.x - cx, loc.y - cy, 0))
        if radial.length < w * 0.06:
            continue
        hit_faces.add(face_i)

# Knee UV hard exclude
knee_boxes = [
    (0.52, 0.66, 0.85, 0.99),
    (0.76, 0.90, 0.46, 0.62),
]


def in_knee(u, v):
    for umin, umax, vmin, vmax in knee_boxes:
        if umin <= u <= umax and vmin <= v <= vmax:
            return True
    return False


# Switch to edit mesh for UV raster (original local mesh)
bm.free()
bpy.ops.object.mode_set(mode="EDIT")
bm2 = bmesh.from_edit_mesh(src)
bm2.faces.ensure_lookup_table()
uv_lay = bm2.loops.layers.uv.active

# Filter hit faces by knee UV + collect
final = set()
for fi in hit_faces:
    face = bm2.faces[fi]
    uvs = [loop[uv_lay].uv for loop in face.loops]
    cu = sum(p.x for p in uvs) / len(uvs)
    cv = sum(p.y for p in uvs) / len(uvs)
    if in_knee(cu, cv) or any(in_knee(p.x, p.y) for p in uvs):
        continue
    final.add(fi)
    face.select = True

for face in bm2.faces:
    if face.index not in final:
        face.select = False

# Grow 2 rings so we don't miss belt connectors / flap edges
adj = defaultdict(set)
for edge in bm2.edges:
    linked = edge.link_faces
    if len(linked) == 2:
        adj[linked[0].index].add(linked[1].index)
        adj[linked[1].index].add(linked[0].index)

grow = set(final)
for _ in range(2):
    add = set()
    for fi in grow:
        for nb in adj[fi]:
            if nb in grow:
                continue
            face = bm2.faces[nb]
            uvs = [loop[uv_lay].uv for loop in face.loops]
            cu = sum(p.x for p in uvs) / len(uvs)
            cv = sum(p.y for p in uvs) / len(uvs)
            if in_knee(cu, cv) or any(in_knee(p.x, p.y) for p in uvs):
                continue
            # world centroid height check
            c = sum((mw @ v.co for v in face.verts), Vector()) / len(face.verts)
            if not (minz + h * 0.20 <= c.z <= minz + h * 0.53):
                continue
            if abs(c.x - cx) > w * 0.18:
                continue
            add.add(nb)
    grow |= add

final = grow
for face in bm2.faces:
    face.select = face.index in final

W = H = 2048
mask = bytearray(W * H)


def bary(px, py, ax, ay, bx, by, cx_, cy_):
    v0x, v0y = bx - ax, by - ay
    v1x, v1y = cx_ - ax, cy_ - ay
    v2x, v2y = px - ax, py - ay
    d00 = v0x * v0x + v0y * v0y
    d01 = v0x * v1x + v0y * v1y
    d11 = v1x * v1x + v1y * v1y
    d20 = v2x * v0x + v2y * v0y
    d21 = v2x * v1x + v2y * v1y
    denom = d00 * d11 - d01 * d01
    if abs(denom) < 1e-12:
        return (-1, -1, -1)
    v = (d11 * d20 - d01 * d21) / denom
    w_ = (d00 * d21 - d01 * d20) / denom
    u = 1 - v - w_
    return u, v, w_


filled = 0
xs_sel = []
ys_sel = []
zs_sel = []
for face in bm2.faces:
    if not face.select:
        continue
    c = sum((mw @ v.co for v in face.verts), Vector()) / len(face.verts)
    xs_sel.append(c.x)
    ys_sel.append(c.y)
    zs_sel.append(c.z)
    uvs = [(loop[uv_lay].uv.x, loop[uv_lay].uv.y) for loop in face.loops]
    for i in range(1, len(uvs) - 1):
        tri = [uvs[0], uvs[i], uvs[i + 1]]
        us = [p[0] for p in tri]
        vs = [p[1] for p in tri]
        x0i = max(0, int(min(us) * (W - 1)) - 1)
        x1i = min(W - 1, int(max(us) * (W - 1)) + 1)
        y0i = max(0, int((1 - max(vs)) * (H - 1)) - 1)
        y1i = min(H - 1, int((1 - min(vs)) * (H - 1)) + 1)
        ax, ay = tri[0]
        bx, by = tri[1]
        cx_, cy_ = tri[2]
        for yy in range(y0i, y1i + 1):
            for xx in range(x0i, x1i + 1):
                pu = xx / (W - 1)
                pv = 1.0 - yy / (H - 1)
                u, v, w_ = bary(pu, pv, ax, ay, bx, by, cx_, cy_)
                if u >= -0.01 and v >= -0.01 and w_ >= -0.01:
                    mask[yy * W + xx] = 255
                    filled += 1

for umin, umax, vmin, vmax in knee_boxes:
    x0i = int(umin * (W - 1))
    x1i = int(umax * (W - 1))
    y0i = int((1 - vmax) * (H - 1))
    y1i = int((1 - vmin) * (H - 1))
    for yy in range(max(0, y0i), min(H, y1i + 1)):
        for xx in range(max(0, x0i), min(W, x1i + 1)):
            mask[yy * W + xx] = 0

out_mask = r"e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v19.png"
img = bpy.data.images.new("loin19", width=W, height=H, alpha=False)
pixels = [0.0] * (W * H * 4)
for yy in range(H):
    row = H - 1 - yy
    for xx in range(W):
        i = (yy * W + xx) * 4
        val = 1.0 if mask[row * W + xx] else 0.0
        pixels[i] = pixels[i + 1] = pixels[i + 2] = val
        pixels[i + 3] = 1.0
img.pixels = pixels
img.filepath_raw = out_mask
img.file_format = "PNG"
img.save()

# Separate for OBJ check
bpy.ops.mesh.duplicate()
bpy.ops.mesh.separate(type="SELECTED")
bpy.ops.object.mode_set(mode="OBJECT")
cloth = None
for o in bpy.data.objects:
    if o.type == "MESH" and o.name != obj.name and "golumn" in o.name.lower():
        cloth = o
if cloth:
    bpy.ops.object.select_all(action="DESELECT")
    cloth.select_set(True)
    bpy.context.view_layer.objects.active = cloth
    bpy.ops.wm.obj_export(
        filepath=r"e:/Dungeon Core/tmp/golumn-loin-selected-v19.obj",
        export_selected_objects=True,
        export_materials=False,
    )

result = {
    "hit_faces_raw": len(hit_faces),
    "selected": len(final),
    "filled": filled,
    "frac": filled / (W * H),
    "world_bbox": {
        "x": [min(xs_sel), max(xs_sel)] if xs_sel else None,
        "y": [min(ys_sel), max(ys_sel)] if ys_sel else None,
        "z": [min(zs_sel), max(zs_sel)] if zs_sel else None,
    },
    "cloth_verts": len(cloth.data.vertices) if cloth else 0,
    "mask": out_mask,
}
open(r"e:/Dungeon Core/tmp/golumn-loin-mask-v19.json", "w").write(json.dumps(result, indent=2))
print("DONE", result)
