import bpy
import bmesh
import json
from mathutils import Vector
from collections import defaultdict

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r"D:/DungeonCore/Golumn.Fbx", automatic_bone_orientation=True)
obj = max([o for o in bpy.data.objects if o.type == "MESH"], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
mw = obj.matrix_world
src = obj.data

bpy.ops.object.mode_set(mode="EDIT")
bm = bmesh.from_edit_mesh(src)
bm.faces.ensure_lookup_table()
uv_lay = bm.loops.layers.uv.active

faces_info = []
for face in bm.faces:
    c = sum((mw @ v.co for v in face.verts), Vector()) / len(face.verts)
    n = (mw.to_3x3() @ face.normal).normalized()
    faces_info.append((face.index, c, n, face))

xs = [fi[1].x for fi in faces_info]
ys = [fi[1].y for fi in faces_info]
zs = [fi[1].z for fi in faces_info]
cx = (min(xs) + max(xs)) * 0.5
h = max(zs) - min(zs)
w = max(xs) - min(xs)
d = max(ys) - min(ys)
minz = min(zs)

cands = []
for idx, c, n, face in faces_info:
    if abs(c.x - cx) > w * 0.09:
        continue
    if not (minz + h * 0.20 <= c.z <= minz + h * 0.52):
        continue
    cands.append((idx, c, n, face))

bins = defaultdict(list)
for idx, c, n, face in cands:
    key = (int((c.x - cx) / (w * 0.015)), int((c.z - minz) / (h * 0.012)))
    bins[key].append((idx, c, n, face))

front_ids = set()
for key, items in bins.items():
    items.sort(key=lambda t: t[1].y)
    best_y = items[0][1].y
    for idx, c, n, face in items:
        if c.y <= best_y + d * 0.03 and n.y < 0.35:
            front_ids.add(idx)

ys_all_mid = sorted(c.y for _, c, _, _ in cands)
y_cut = ys_all_mid[int(len(ys_all_mid) * 0.35)]

knee_boxes = [
    (0.52, 0.66, 0.85, 0.99),
    (0.76, 0.90, 0.46, 0.62),
]


def in_knee(u, v):
    for umin, umax, vmin, vmax in knee_boxes:
        if umin <= u <= umax and vmin <= v <= vmax:
            return True
    return False


final = set()
for face in bm.faces:
    face.select = False
    if face.index not in front_ids:
        continue
    c = faces_info[face.index][1]
    if c.y > y_cut:
        continue
    if abs(c.x - cx) > w * 0.07:
        continue
    uvs = [loop[uv_lay].uv for loop in face.loops]
    cu = sum(p.x for p in uvs) / len(uvs)
    cv = sum(p.y for p in uvs) / len(uvs)
    if in_knee(cu, cv):
        continue
    if any(in_knee(p.x, p.y) for p in uvs):
        continue
    if c.z < minz + h * 0.26 and not (0.35 <= cu <= 0.50):
        continue
    face.select = True
    final.add(face.index)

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
for face in bm.faces:
    if not face.select:
        continue
    uvs = [(loop[uv_lay].uv.x, loop[uv_lay].uv.y) for loop in face.loops]
    for i in range(1, len(uvs) - 1):
        tri = [uvs[0], uvs[i], uvs[i + 1]]
        us = [p[0] for p in tri]
        vs = [p[1] for p in tri]
        x0 = max(0, int(min(us) * (W - 1)) - 1)
        x1 = min(W - 1, int(max(us) * (W - 1)) + 1)
        y0 = max(0, int((1 - max(vs)) * (H - 1)) - 1)
        y1 = min(H - 1, int((1 - min(vs)) * (H - 1)) + 1)
        ax, ay = tri[0]
        bx, by = tri[1]
        cx_, cy_ = tri[2]
        for yy in range(y0, y1 + 1):
            for xx in range(x0, x1 + 1):
                pu = xx / (W - 1)
                pv = 1.0 - yy / (H - 1)
                u, v, w_ = bary(pu, pv, ax, ay, bx, by, cx_, cy_)
                if u >= -0.01 and v >= -0.01 and w_ >= -0.01:
                    mask[yy * W + xx] = 255
                    filled += 1

for umin, umax, vmin, vmax in knee_boxes:
    x0 = int(umin * (W - 1))
    x1 = int(umax * (W - 1))
    y0 = int((1 - vmax) * (H - 1))
    y1 = int((1 - vmin) * (H - 1))
    for yy in range(max(0, y0), min(H, y1 + 1)):
        for xx in range(max(0, x0), min(W, x1 + 1)):
            mask[yy * W + xx] = 0

out_mask = r"e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v15.png"
img = bpy.data.images.new("loin15", width=W, height=H, alpha=False)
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

result = {"selected": len(final), "filled": filled, "mask": out_mask}
open(r"e:/Dungeon Core/tmp/golumn-loin-mask-v15.json", "w").write(json.dumps(result, indent=2))
print("DONE", result)
