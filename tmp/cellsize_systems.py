import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
if world is None:
    raise RuntimeError("PIE world missing")

grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break
if grid is None:
    raise RuntimeError("grid missing")

cell = float(grid.get_editor_property("CellSize"))
grid_size = int(grid.get_editor_property("GridSize"))
print("CELLSIZE_SYS cell", cell, "grid", grid_size, "cam", grid.get_editor_property("CamDist"))

floor = grid.get_editor_property("Floor")
locs = []
scales = []
for i in range(floor.get_instance_count()):
    xf = floor.get_instance_transform(i, True)
    locs.append(xf.translation)
    scales.append(xf.scale3d)
xs = sorted({round(p.x, 1) for p in locs})
ys = sorted({round(p.y, 1) for p in locs})
print("CELLSIZE_SYS floor_xs", xs, "ys", ys)
if xs and ys:
    span_x = (max(xs) - min(xs)) + cell
    span_y = (max(ys) - min(ys)) + cell
    print("CELLSIZE_SYS chamber_span", span_x, span_y)
print("CELLSIZE_SYS floor_scale0", scales[0] if scales else None)

fog = grid.get_editor_property("Fog")
print("CELLSIZE_SYS fog_count", fog.get_instance_count() if fog else None)
if fog and fog.get_instance_count() > 0:
    fxf = fog.get_instance_transform(0, True)
    print("CELLSIZE_SYS fog0", fxf.translation, fxf.scale3d)
    fmesh = fog.get_editor_property("static_mesh")
    if fmesh:
        b = fmesh.get_bounds()
        print("CELLSIZE_SYS fog_mesh_extent", b.box_extent, "origin", b.origin)
        print("CELLSIZE_SYS fog_world_xy", b.box_extent.x * 2.0 * fxf.scale3d.x, b.box_extent.y * 2.0 * fxf.scale3d.y)

walls = grid.get_editor_property("Wall")
print("CELLSIZE_SYS wall_count", walls.get_instance_count() if walls else None)
if walls and walls.get_instance_count() > 0:
    wlocs = []
    for i in range(min(walls.get_instance_count(), 12)):
        wxf = walls.get_instance_transform(i, True)
        wlocs.append((round(wxf.translation.x, 1), round(wxf.translation.y, 1), round(wxf.translation.z, 1), round(wxf.scale3d.x, 3), round(wxf.scale3d.z, 3)))
    print("CELLSIZE_SYS wall_sample", wlocs)

lamps = grid.get_editor_property("LampMeshes")
print("CELLSIZE_SYS lamp_count", len(lamps) if lamps else 0)
if lamps:
    for i, lamp in enumerate(lamps[:6]):
        loc = lamp.get_world_location()
        print("CELLSIZE_SYS lamp", i, loc)

# stair fit from live instance, scale once
stairs = grid.get_editor_property("Stairs")
item_inst = list(grid.get_editor_property("ItemInst"))
placed = list(grid.get_editor_property("Placed"))
stair_idx = None
for i, pid in enumerate(placed):
    if pid == 17 or pid == 16:
        stair_idx = i
        break
print("CELLSIZE_SYS stair_idx", stair_idx, "placed_id", placed[stair_idx] if stair_idx is not None else None)
if stair_idx is not None and stairs.get_instance_count() > 0:
    inst = item_inst[stair_idx]
    sxf = stairs.get_instance_transform(inst, True)
    mesh = stairs.get_editor_property("static_mesh")
    bounds = mesh.get_bounds()
    run = max(bounds.box_extent.x, bounds.box_extent.y) * 2.0 * sxf.scale3d.x
    print("CELLSIZE_SYS stair_inst_scale", sxf.scale3d, "run", run, "fits", run <= cell + 0.5)
    print("CELLSIZE_SYS stair_loc", sxf.translation)

# store component scales / mesh XY vs cell
names = [
    "Items", "ManaGens", "MonsterGens", "BeamTraps", "PlateTraps", "GravTraps",
    "LootBaits", "SporeGens", "MapTables", "LeyConduits", "ManaReservoirs",
    "SiphonFonts", "MirrorPillars", "DragLattices", "Stairs",
]
for name in names:
    comp = grid.get_editor_property(name)
    if comp is None:
        print("CELLSIZE_SYS store", name, "missing")
        continue
    mesh = comp.get_editor_property("static_mesh")
    rel = comp.get_editor_property("relative_scale3d")
    if mesh is None:
        print("CELLSIZE_SYS store", name, "no_mesh", "rel", rel)
        continue
    b = mesh.get_bounds()
    wx = b.box_extent.x * 2.0 * rel.x
    wy = b.box_extent.y * 2.0 * rel.y
    wz = b.box_extent.z * 2.0 * rel.z
    print("CELLSIZE_SYS store", name, mesh.get_name(), "xy", round(max(wx, wy), 1), "z", round(wz, 1), "rel", round(rel.x, 3), "over", max(wx, wy) > cell + 1.0)
