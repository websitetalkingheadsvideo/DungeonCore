"""Assign brown loincloth material to pelvis-front mesh islands."""
import bpy
import bmesh
import json
from collections import defaultdict
from mathutils import Vector

OUT = r"e:/Dungeon Core/tmp/golumn-loin-faces-v27.json"

obj = bpy.data.objects["golumn"]
bpy.context.view_layer.objects.active = obj
obj.select_set(True)
bpy.ops.object.mode_set(mode="OBJECT")

for p in obj.data.polygons:
    p.material_index = 0
    p.select = False

mw = obj.matrix_world
src = obj.data

bm = bmesh.new()
bm.from_mesh(src)
bm.faces.ensure_lookup_table()
bm.verts.ensure_lookup_table()

# World-space centers
face_center = {}
for f in bm.faces:
    face_center[f.index] = mw @ f.calc_center_median()

# Adjacency (topology in local mesh — correct for islands)
adj = defaultdict(list)
for e in bm.edges:
    lf = e.link_faces
    if len(lf) == 2:
        a, b = lf[0].index, lf[1].index
        adj[a].append(b)
        adj[b].append(a)

visited = set()
islands = []  # list of sets of face indices
for f in bm.faces:
    if f.index in visited:
        continue
    stack = [f.index]
    comp = set()
    while stack:
        i = stack.pop()
        if i in visited:
            continue
        visited.add(i)
        comp.add(i)
        for n in adj[i]:
            if n not in visited:
                stack.append(n)
    islands.append(comp)

# Global bounds from face centers
all_c = list(face_center.values())
minx = min(c.x for c in all_c)
maxx = max(c.x for c in all_c)
miny = min(c.y for c in all_c)
maxy = max(c.y for c in all_c)
minz = min(c.z for c in all_c)
maxz = max(c.z for c in all_c)
cx = 0.5 * (minx + maxx)
cy = 0.5 * (miny + maxy)
h = maxz - minz
w = maxx - minx
d = maxy - miny

# Score islands for loincloth-ness
scored = []
for comp in islands:
    cs = [face_center[i] for i in comp]
    n = len(comp)
    if n < 8:
        continue
    cz = sum(c.z for c in cs) / n
    cy_i = sum(c.y for c in cs) / n
    cx_i = sum(c.x for c in cs) / n
    zmin = min(c.z for c in cs)
    zmax = max(c.z for c in cs)
    ymin = min(c.y for c in cs)
    # pelvis band
    in_pelvis_z = (minz + h * 0.18) <= cz <= (minz + h * 0.55)
    hangs_low = zmin <= (minz + h * 0.40)
    front = cy_i <= cy + d * 0.02 and ymin <= cy
    near_center = abs(cx_i - cx) <= w * 0.28
    # reject huge body islands
    if n > 5000:
        continue
    if not in_pelvis_z:
        continue
    if not near_center:
        continue
    score = 0.0
    if front:
        score += 3.0
    if hangs_low:
        score += 2.0
    # prefer frontmost
    score += max(0.0, (cy - cy_i) / max(d, 1e-6)) * 4.0
    # prefer mid size cloth sheets
    if 30 <= n <= 2500:
        score += 1.5
    # waistband-like: higher, wraps
    zspan = zmax - zmin
    if zspan < h * 0.12 and (minz + h * 0.40) <= cz <= (minz + h * 0.52):
        score += 1.0  # belt candidate
    scored.append(
        {
            "n": n,
            "score": score,
            "cz": cz,
            "cy": cy_i,
            "cx": cx_i,
            "zmin": zmin,
            "zmax": zmax,
            "ymin": ymin,
            "faces": sorted(comp),
        }
    )

scored.sort(key=lambda s: s["score"], reverse=True)

# Take top-scoring islands until we have enough cloth coverage, with score floor
loin_faces = set()
picked = []
for s in scored:
    if s["score"] < 2.5 and picked:
        break
    if s["score"] < 1.8:
        continue
    # avoid picking clear thigh slabs: if island is large and not front enough
    if s["n"] > 800 and s["cy"] > cy - d * 0.01:
        continue
    loin_faces.update(s["faces"])
    picked.append({k: s[k] for k in ("n", "score", "cz", "cy", "cx", "zmin", "zmax", "ymin")})
    if len(loin_faces) > 3500:
        break

# If tip face island exists, force-include it
# Find lowest front face near center as tip
tip_fi = None
tip_z = 1e9
for fi, c in face_center.items():
    if abs(c.x - cx) > w * 0.06:
        continue
    if c.z < tip_z and c.y < cy:
        tip_z = c.z
        tip_fi = fi
tip_island = None
if tip_fi is not None:
    for comp in islands:
        if tip_fi in comp:
            tip_island = comp
            break
if tip_island is not None and len(tip_island) <= 4000:
    loin_faces.update(tip_island)
    picked.append({"forced_tip_island": len(tip_island), "tip_fi": tip_fi})

bm.free()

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
        bsdf.inputs["Base Color"].default_value = (0.32, 0.13, 0.05, 1.0)
        bsdf.inputs["Metallic"].default_value = 0.0
        bsdf.inputs["Roughness"].default_value = 0.88

while len(obj.material_slots) < 2:
    bpy.ops.object.material_slot_add()
obj.material_slots[0].material = mat_body
obj.material_slots[1].material = mat_loin

bpy.ops.object.mode_set(mode="EDIT")
ebm = bmesh.from_edit_mesh(src)
ebm.faces.ensure_lookup_table()
for f in ebm.faces:
    is_loin = f.index in loin_faces
    f.material_index = 1 if is_loin else 0
    f.select = is_loin
bmesh.update_edit_mesh(src)
bpy.ops.object.mode_set(mode="OBJECT")

payload = {
    "n_islands": len(islands),
    "scored": len(scored),
    "picked": picked[:20],
    "loin_faces": len(loin_faces),
    "cx": cx,
    "cy": cy,
    "h": h,
    "d": d,
    "faces": sorted(loin_faces),
}
open(OUT, "w", encoding="utf-8").write(json.dumps(payload))
print(
    json.dumps(
        {
            "n_islands": payload["n_islands"],
            "scored": payload["scored"],
            "loin_faces": payload["loin_faces"],
            "picked_n": [p.get("n", p) for p in picked[:12]],
            "picked_scores": [p.get("score") for p in picked[:12] if "score" in p],
        }
    )
)
