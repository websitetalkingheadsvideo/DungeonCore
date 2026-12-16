# Stage 1 mesh check - READ ONLY, makes no edits.
# Set NAME, paste into execute_blender_code.
import bpy, bmesh, numpy as np
from collections import defaultdict

NAME = "Starving Beast"
o = bpy.data.objects[NAME]; me = o.data

def shells_of(bm):
    n = len(bm.verts); par = list(range(n))
    def find(x):
        while par[x] != x:
            par[x] = par[par[x]]; x = par[x]
        return x
    for e in bm.edges:
        a, b = find(e.verts[0].index), find(e.verts[1].index)
        if a != b: par[a] = b
    c = defaultdict(int)
    for i in range(n): c[find(i)] += 1
    return sorted(c.values(), reverse=True)

print("=== TRANSFORM ===")
print("parent:", o.parent.name if o.parent else None, "| loc:", [round(x,4) for x in o.location],
      "| rot_deg:", [round(np.degrees(a),2) for a in o.rotation_euler], "| scale:", [round(x,4) for x in o.scale])
print("dims m:", [round(x,4) for x in o.dimensions], "| in cm:", [round(x*100,1) for x in o.dimensions])
print("origin at world:", [round(x,4) for x in o.matrix_world.translation])

bm = bmesh.new(); bm.from_mesh(me)
bm.verts.ensure_lookup_table(); bm.edges.ensure_lookup_table(); bm.faces.ensure_lookup_table()
tris = sum(len(f.verts) - 2 for f in bm.faces)
print("\n=== TOPOLOGY ===")
print("verts %d  edges %d  faces %d  tris %d" % (len(bm.verts), len(bm.edges), len(bm.faces), tris))
sh = shells_of(bm)
print("shells:", len(sh), "| largest 8:", sh[:8])
el = np.array([e.calc_length() for e in bm.edges])
print("edge mm: median %.3f  min %.5f  max %.2f" % (np.median(el)*1000, el.min()*1000, el.max()*1000))
print("boundary edges:", sum(1 for e in bm.edges if len(e.link_faces) == 1))
print("non-manifold edges (>2 faces):", sum(1 for e in bm.edges if len(e.link_faces) > 2))
print("loose verts:", sum(1 for v in bm.verts if not v.link_edges))
print("zero-length edges (<1um):", int((el < 1e-6).sum()))
ar = np.array([f.calc_area() for f in bm.faces])
print("zero-area faces (<1e-9):", int((ar < 1e-9).sum()))
print("tri/quad/ngon: %d / %d / %d" % (sum(1 for f in bm.faces if len(f.verts)==3),
      sum(1 for f in bm.faces if len(f.verts)==4), sum(1 for f in bm.faces if len(f.verts)>4)))
bad = 0; interior = 0
for e in bm.edges:
    if len(e.link_faces) == 2:
        interior += 1
        pair = {e.verts[0].index, e.verts[1].index}
        ds = []
        for f in e.link_faces:
            vs = [v.index for v in f.verts]
            for i in range(len(vs)):
                a, b = vs[i], vs[(i+1) % len(vs)]
                if {a, b} == pair: ds.append((a, b)); break
        if len(ds) == 2 and ds[0] == ds[1]: bad += 1
print("interior edges:", interior, "| inconsistent winding:", bad)
print("flat-shaded faces: %d of %d" % (sum(1 for f in bm.faces if not f.smooth), len(bm.faces)))
if bm.loops.layers.uv:
    uvl = bm.loops.layers.uv.verify()
    uv = np.array([[l[uvl].uv.x, l[uvl].uv.y] for f in bm.faces for l in f.loops])
    print("UV layers:", [l.name for l in me.uv_layers], "| range u %.3f..%.3f v %.3f..%.3f"
          % (uv[:,0].min(), uv[:,0].max(), uv[:,1].min(), uv[:,1].max()))
else:
    print("UV layers: NONE")
bm.free()

print("\n=== WELD PREVIEW ===")
for t in (0.0005, 0.001, 0.002, 0.005):
    b2 = bmesh.new(); b2.from_mesh(me)
    bmesh.ops.remove_doubles(b2, verts=b2.verts, dist=t)
    b2.verts.ensure_lookup_table(); b2.edges.ensure_lookup_table(); b2.faces.ensure_lookup_table()
    s2 = shells_of(b2)
    print("  %.1f mm -> shells %4d  verts %6d  faces %6d" % (t*1000, len(s2), len(b2.verts), len(b2.faces)))
    b2.free()

print("\n=== MATERIALS / TEXTURES ===")
for i, ms in enumerate(o.material_slots):
    m = ms.material
    print(" slot%d: %s" % (i, m.name if m else None))
    if m and m.use_nodes:
        for nd in m.node_tree.nodes:
            if nd.type == 'BSDF_PRINCIPLED':
                for k in ("Base Color", "Metallic", "Roughness", "Normal", "Alpha"):
                    if k in nd.inputs:
                        inp = nd.inputs[k]
                        src = inp.links[0].from_node.type if inp.links else "-"
                        val = None if inp.links else (round(inp.default_value, 3) if not hasattr(inp.default_value, '__len__') else [round(v,3) for v in inp.default_value])
                        print("    %-11s linked:%-14s value:%s" % (k, src, val))
            if nd.type == 'TEX_IMAGE' and nd.image:
                im = nd.image
                print("    image: %s %dx%d packed:%s filepath:%r" % (im.name, im.size[0], im.size[1], bool(im.packed_file), im.filepath))

print("\n=== RIG / KEYS ===")
print("vertex groups:", len(o.vertex_groups))
print("modifiers:", [mo.type for mo in o.modifiers] or "none")
kb = me.shape_keys.key_blocks if me.shape_keys else None
print("shape keys:", len(kb) if kb else 0)
if kb and len(kb) > 1:
    nv = len(me.vertices)
    basis = np.empty(nv*3, dtype=np.float32); kb[0].data.foreach_get("co", basis)
    buf = np.empty(nv*3, dtype=np.float32); mx = 0.0; moved = 0
    for k in kb[1:]:
        k.data.foreach_get("co", buf)
        d = np.linalg.norm((buf - basis).reshape(-1,3), axis=1)
        mx = max(mx, float(d.max())); moved += int((d > 0.0094).sum())
    print("  max displacement %.6f mm | verts moving >0.1mm: %d" % (mx*1000, moved))
