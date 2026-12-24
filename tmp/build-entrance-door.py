"""Run in Blender with imports/blender/Entrance/Entrance.blend open: split the one-piece Entrance (geometry_0)
into Entrance_Frame (doorway cut through, brick lining, lantern glass in its own slot) and Entrance_Door (wood on both sides, origin on the hinge)."""
import bpy, bmesh, math
from mathutils import Vector

HX, ZB, ZT = 0.142, -0.3605, 0.127   # doorway half width, bottom, top
MID = 0.1715                         # middle of the door's thickness, before it moves to the join
JOIN = 0.208                         # back of the frame, where the two halves meet
sc = bpy.data.scenes["Entrance"]; bpy.context.window.scene = sc
src = bpy.data.objects["geometry_0"]
for n in ("Preview_Back", "Entrance_Frame", "Entrance_Door"):
    if n in bpy.data.objects: bpy.data.objects.remove(bpy.data.objects[n], do_unlink=True)


def load():
    bm = bmesh.new(); bm.from_mesh(src.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6); bm.normal_update(); return bm


def inrect(f, x0, x1, z0, z1, m=0):
    c = f.calc_center_median(); return x0 - m < c.x < x1 + m and z0 - m < c.z < z1 + m


def cut(bm, r, faces=None):
    """Slice along the rectangle's four sides; with no faces given, also drop what is outside it."""
    x0, x1, z0, z1 = r; fs = set(faces or [])
    for co, no in (((x0, 0, 0), (-1, 0, 0)), ((x1, 0, 0), (1, 0, 0)), ((0, 0, z0), (0, 0, -1)), ((0, 0, z1), (0, 0, 1))):
        live = [f for f in fs if f.is_valid] if faces else list(bm.faces)
        geom = set(live)
        for f in live: geom.update(f.edges); geom.update(f.verts)
        out = bmesh.ops.bisect_plane(bm, geom=list(geom), plane_co=co, plane_no=no, clear_outer=not faces, dist=1e-7)
        if faces: fs = {f for f in out["geom"] if isinstance(f, bmesh.types.BMFace)} | {f for f in fs if f.is_valid}


def drop(bm, test): bmesh.ops.delete(bm, geom=[f for f in bm.faces if test(f)], context='FACES')


def finish(bm, name):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); me.materials.append(src.data.materials[0])
    o = bpy.data.objects.new(name, me); sc.collection.objects.link(o); return o


# door
r = x0, x1, z0, z1 = -0.1365, 0.1425, -0.3595, 0.1255
bm = load(); drop(bm, lambda f: not (inrect(f, *r, .012) and .1 < f.calc_center_median().y < .2)); cut(bm, r)
for v in bm.verts:  # flatten what the frame left on the door's edges
    if (v.co.x < x0 + .008 or v.co.x > x1 - .003 or v.co.z < z0 + .004 or v.co.z > z1 - .003) and v.co.y < .157: v.co.y = .157
for v in bm.verts:
    v.co.x = (v.co.x - x0) * (2 * HX - .003) / (x1 - x0); v.co.z = ZB + .0015 + (v.co.z - z0) * (ZT - ZB - .003) / (z1 - z0)
out = bmesh.ops.extrude_edge_only(bm, edges=[e for e in bm.edges if e.is_boundary])
for v in out["geom"]:
    if isinstance(v, bmesh.types.BMVert): v.co.y = MID
out = bmesh.ops.duplicate(bm, geom=list(bm.faces) + list(bm.edges) + list(bm.verts))
for v in out["geom"]:
    if isinstance(v, bmesh.types.BMVert): v.co.y = 2 * MID - v.co.y
bmesh.ops.remove_doubles(bm, verts=[v for v in bm.verts if abs(v.co.y - MID) < 1e-6], dist=1e-6)
bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
for v in bm.verts: v.co.y -= MID
bm.normal_update()
side = lambda s: sum(f.normal.y * f.calc_area() for f in bm.faces if s * f.calc_center_median().y > .003)
sides, holes = (side(-1), side(1)), sum(e.is_boundary for e in bm.edges)
door = finish(bm, "Entrance_Door"); door.location = (-HX + .0015, JOIN, 0)

# frame
bm = load(); hole = (-HX, HX, ZB, ZT); behind = lambda f: f.calc_center_median().y > .1
cut(bm, hole, [f for f in bm.faces if inrect(f, *hole, .012) and behind(f)])
drop(bm, lambda f: inrect(f, *hole) and behind(f))


def lining(r, fn, want):
    """Copy a piece of the back wall's brick onto one side of the doorway."""
    b = load(); drop(b, lambda f: not (inrect(f, *r, .012) and f.calc_center_median().y > .2 and f.normal.y > .3)); cut(b, r)
    for v in b.verts: v.co = Vector(fn(v.co.x, (v.co.y - .207) * .3, v.co.z))
    b.normal_update()
    if sum((f.normal * f.calc_area() for f in b.faces), Vector()).dot(Vector(want)) < 0: bmesh.ops.reverse_faces(b, faces=list(b.faces))
    m = bpy.data.meshes.new("lining"); b.to_mesh(m); b.free(); bm.from_mesh(m); bpy.data.meshes.remove(m)


END = JOIN - .0005
lining((.30, .30 + END - .133, ZB, ZT), lambda x, y, z: (-HX + y, .133 + x - .30, z), (1, 0, 0))
lining((.30, .30 + END - .133, ZB, ZT), lambda x, y, z: (HX - y, .133 + x - .30, z), (-1, 0, 0))
lining((-HX, HX, .19, .19 + END - .129), lambda x, y, z: (x, .129 + z - .19, ZT - y), (0, 0, -1))
lining((-HX, HX, .19, .19 + END - .098), lambda x, y, z: (x, .098 + z - .19, ZB + y), (0, 0, 1))
frame = finish(bm, "Entrance_Frame")

# lantern glass: its own material slot, painted from the glass in the wall lamp's texture (M_LanternWall glows there)
glass = bpy.data.materials.get("Lantern_Glass") or bpy.data.materials.new("Lantern_Glass")
frame.data.materials.append(glass); uv = frame.data.uv_layers.active.data; panes = {}
for p in frame.data.polygons:
    for lamp, axis in enumerate((Vector((-.2152, -.0747, 0)), Vector((.2209, -.0748, 0)))):
        d = p.center - axis
        if d.x ** 2 + d.y ** 2 > .036 ** 2 or not -.0628 < p.center.z < -.0156 or abs(p.normal.z) > .35: continue
        for k in range(6):
            out = Vector((math.cos(math.radians(60 * k + 30)), math.sin(math.radians(60 * k + 30)), 0)); along = Vector((-out.y, out.x, 0))
            if p.normal.dot(out) > .85 and d.dot(out) > .012 and abs(d.dot(along)) < .0092:
                p.material_index = 1; panes[lamp, k] = panes.get((lamp, k), 0) + p.area
                for i in p.loop_indices:
                    v = frame.data.vertices[frame.data.loops[i].vertex_index].co
                    uv[i].uv = (.578 + (v - axis).dot(along) * 4, .805 + (v.z + .039) * 3)
src.hide_render = True; src.hide_set(True)
print("ENTRANCE door", len(door.data.polygons), "frame", len(frame.data.polygons), "sides", sides, "holes", holes, "glass panes", len(panes))
