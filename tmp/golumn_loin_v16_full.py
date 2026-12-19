"""Select full loincloth: hanging flap + waistband + side strips. Exclude knee UV boxes."""
import bpy
import bmesh
import json
from mathutils import Vector
from collections import defaultdict, deque

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=r"D:/DungeonCore/Golumn.Fbx", automatic_bone_orientation=True)
obj = max([o for o in bpy.data.objects if o.type == "MESH"], key=lambda o: len(o.data.vertices))
bpy.context.view_layer.objects.active = obj
mw = obj.matrix_world
src = obj.data

pelvis_idx = next(vg.index for vg in obj.vertex_groups if vg.name.lower() == "pelvis")
thigh_idxs = [vg.index for vg in obj.vertex_groups if "thigh" in vg.name.lower()]


def pelvis_w(vi: int) -> float:
    for g in src.vertices[vi].groups:
        if g.group == pelvis_idx:
            return g.weight
    return 0.0


def thigh_w(vi: int) -> float:
    s = 0.0
    for g in src.vertices[vi].groups:
        if g.group in thigh_idxs:
            s += g.weight
    return s


bpy.ops.object.mode_set(mode="EDIT")
bm = bmesh.from_edit_mesh(src)
bm.faces.ensure_lookup_table()
bm.verts.ensure_lookup_table()
uv_lay = bm.loops.layers.uv.active

faces_info = []
for face in bm.faces:
    c = sum((mw @ v.co for v in face.verts), Vector()) / len(face.verts)
    n = (mw.to_3x3() @ face.normal).normalized()
    pw = sum(pelvis_w(v.index) for v in face.verts) / len(face.verts)
    tw = sum(thigh_w(v.index) for v in face.verts) / len(face.verts)
    uvs = [loop[uv_lay].uv for loop in face.loops]
    cu = sum(p.x for p in uvs) / len(uvs)
    cv = sum(p.y for p in uvs) / len(uvs)
    faces_info.append({"i": face.index, "c": c, "n": n, "pw": pw, "tw": tw, "cu": cu, "cv": cv, "uvs": uvs})

xs = [f["c"].x for f in faces_info]
ys = [f["c"].y for f in faces_info]
zs = [f["c"].z for f in faces_info]
cx = (min(xs) + max(xs)) * 0.5
h = max(zs) - min(zs)
w = max(xs) - min(xs)
d = max(ys) - min(ys)
minz = min(zs)

# Known knee UV boxes — hard exclude
knee_boxes = [
    (0.52, 0.66, 0.85, 0.99),
    (0.76, 0.90, 0.46, 0.62),
]


def in_knee(u: float, v: float) -> bool:
    for umin, umax, vmin, vmax in knee_boxes:
        if umin <= u <= umax and vmin <= v <= vmax:
            return True
    return False


def face_in_knee(fi: dict) -> bool:
    if in_knee(fi["cu"], fi["cv"]):
        return True
    return any(in_knee(p.x, p.y) for p in fi["uvs"])


# Mesh adjacency
adj = defaultdict(set)
for edge in bm.edges:
    linked = edge.link_faces
    if len(linked) == 2:
        adj[linked[0].index].add(linked[1].index)
        adj[linked[1].index].add(linked[0].index)

# --- Seeds: hanging front flap (camera in UE faces character; Blender FBX Y is depth) ---
# Use BOTH +Y and -Y frontmost sheets in crotch, then grow
cands = []
for fi in faces_info:
    c = fi["c"]
    if abs(c.x - cx) > w * 0.10:
        continue
    if not (minz + h * 0.18 <= c.z <= minz + h * 0.48):
        continue
    if face_in_knee(fi):
        continue
    cands.append(fi)

bins = defaultdict(list)
for fi in cands:
    key = (int((fi["c"].x - cx) / (w * 0.015)), int((fi["c"].z - minz) / (h * 0.012)))
    bins[key].append(fi)

# Frontmost toward -Y AND toward +Y (cover both flap sides / UE facing)
seed_ids = set()
for key, items in bins.items():
    items_neg = sorted(items, key=lambda t: t["c"].y)
    items_pos = sorted(items, key=lambda t: -t["c"].y)
    for group in (items_neg[:2], items_pos[:2]):
        best = group[0]["c"].y if group is items_neg[:2] else group[0]["c"].y
        for fi in group:
            if abs(fi["c"].y - group[0]["c"].y) <= d * 0.04:
                seed_ids.add(fi["i"])

# Also seed high-pelvis faces in waist band (belt)
waist_ids = set()
for fi in faces_info:
    c = fi["c"]
    if face_in_knee(fi):
        continue
    if not (minz + h * 0.38 <= c.z <= minz + h * 0.55):
        continue
    if abs(c.x - cx) > w * 0.22:
        continue
    # waistband wrap: pelvis-heavy, not thigh-heavy
    if fi["pw"] >= 0.45 and fi["tw"] <= 0.40:
        waist_ids.add(fi["i"])

seed_ids |= waist_ids

# Grow: stay in cloth region
# - z: hanging tip up through waistband
# - exclude knees
# - allow wider x at waist, narrower below
# - allow either high pelvis OR adjacency from cloth (side strips may have mixed weights)


def allowed(fi: dict) -> bool:
    if face_in_knee(fi):
        return False
    c = fi["c"]
    if not (minz + h * 0.16 <= c.z <= minz + h * 0.56):
        return False
    # wider at waist
    x_tol = w * 0.22 if c.z >= minz + h * 0.38 else w * 0.12
    if abs(c.x - cx) > x_tol:
        return False
    # reject strong thigh/calf knee region at low z
    if c.z < minz + h * 0.28 and fi["tw"] > 0.55:
        return False
    return True


reach = set()
q = deque()
for s in seed_ids:
    if allowed(faces_info[s]):
        reach.add(s)
        q.append(s)

while q:
    cur = q.popleft()
    for nb in adj[cur]:
        if nb in reach:
            continue
        if not allowed(faces_info[nb]):
            continue
        # prefer cloth continuity: either near seed height band or pelvis-ish
        fi = faces_info[nb]
        # don't climb into torso: cut off above waistband
        if fi["c"].z > minz + h * 0.56:
            continue
        # don't crawl down onto shins
        if fi["c"].z < minz + h * 0.16:
            continue
        reach.add(nb)
        q.append(nb)

# Select + rasterize
selected = 0
for face in bm.faces:
    face.select = face.index in reach
    if face.select:
        selected += 1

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
for face in bm.faces:
    if not face.select:
        continue
    c = faces_info[face.index]["c"]
    xs_sel.append(c.x)
    ys_sel.append(c.y)
    zs_sel.append(c.z)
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

# Punch knee boxes
for umin, umax, vmin, vmax in knee_boxes:
    x0 = int(umin * (W - 1))
    x1 = int(umax * (W - 1))
    y0 = int((1 - vmax) * (H - 1))
    y1 = int((1 - vmin) * (H - 1))
    for yy in range(max(0, y0), min(H, y1 + 1)):
        for xx in range(max(0, x0), min(W, x1 + 1)):
            mask[yy * W + xx] = 0

out_mask = r"e:/Dungeon Core/tmp/golumn-loincloth-uvmask-v16.png"
img = bpy.data.images.new("loin16", width=W, height=H, alpha=False)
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

# Export selected for sanity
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
        filepath=r"e:/Dungeon Core/tmp/golumn-loin-selected-v16.obj",
        export_selected_objects=True,
        export_materials=False,
    )

result = {
    "seeds": len(seed_ids),
    "waist_seeds": len(waist_ids),
    "selected": selected,
    "filled": filled,
    "world_bbox": {
        "x": [min(xs_sel), max(xs_sel)] if xs_sel else None,
        "y": [min(ys_sel), max(ys_sel)] if ys_sel else None,
        "z": [min(zs_sel), max(zs_sel)] if zs_sel else None,
    },
    "cloth_verts": len(cloth.data.vertices) if cloth else 0,
    "mask": out_mask,
}
open(r"e:/Dungeon Core/tmp/golumn-loin-mask-v16.json", "w").write(json.dumps(result, indent=2))
print("DONE", result)
