import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
if world is None:
    raise RuntimeError("PIE world missing")

print("CELLSIZE_RECHECK already in dungeon")

grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break
if grid is None:
    raise RuntimeError("grid missing")

cell = float(grid.get_editor_property("CellSize"))
grid_size = int(grid.get_editor_property("GridSize"))
print("CELLSIZE_RECHECK cell", cell, "grid", grid_size, "cam", grid.get_editor_property("CamDist"))

fog = grid.get_editor_property("Fog")
print("CELLSIZE_RECHECK fog_instances", fog.get_instance_count())
if fog.get_instance_count() > 0:
    fxf = fog.get_instance_transform(0, True)
    print("CELLSIZE_RECHECK fog", fxf.translation, fxf.scale3d)
    print("CELLSIZE_RECHECK fog_world_xy", 100.0 * fxf.scale3d.x, 100.0 * fxf.scale3d.y, "map", grid_size * cell)

stairs_comp = grid.get_editor_property("Stairs")
print("CELLSIZE_RECHECK stairs_comp", stairs_comp.get_editor_property("relative_scale3d"), stairs_comp.get_editor_property("relative_location"))

room_ids = list(grid.get_editor_property("RoomId"))
placed = list(grid.get_editor_property("Placed"))
print("CELLSIZE_RECHECK arrays", len(room_ids), len(placed))
center = (grid_size * grid_size - 1) // 2
target = None
for y in range(grid_size):
    for x in range(grid_size):
        idx = y * grid_size + x
        occupied = placed[idx] if idx < len(placed) else 0
        if idx < len(room_ids) and room_ids[idx] > 0 and occupied == 0 and idx != center:
            target = (x, y, idx)
            break
    if target is not None:
        break
print("CELLSIZE_RECHECK target", target)
grid.call_method("StoreDragStart", (16,))
x, y, idx = target
grid.call_method("TryPlace", (x, y))
placed_after = list(grid.get_editor_property("Placed"))
print("CELLSIZE_RECHECK placed", placed_after[idx])

local = stairs_comp.get_instance_transform(0, False)
world_xf = stairs_comp.get_instance_transform(0, True)
center_local = grid.call_method("CellCenter", (idx,))
print("CELLSIZE_RECHECK stair_local", local.translation, local.scale3d)
print("CELLSIZE_RECHECK stair_world", world_xf.translation, world_xf.scale3d)
print("CELLSIZE_RECHECK cell_center", center_local)
actor = grid.get_actor_location()
expect_x = actor.x + center_local.x
expect_y = actor.y + center_local.y
dx = world_xf.translation.x - expect_x
dy = world_xf.translation.y - expect_y
print("CELLSIZE_RECHECK stair_offset", dx, dy, "on_cell", abs(dx) < 1.0 and abs(dy) < 1.0)

mesh = stairs_comp.get_editor_property("static_mesh")
bounds = mesh.get_bounds()
run = max(bounds.box_extent.x, bounds.box_extent.y) * 2.0 * world_xf.scale3d.x
print("CELLSIZE_RECHECK stair_run", run, "fits", run <= cell + 0.5)
print("CELLSIZE_RECHECK feet_z", world_xf.translation.z)

ghost = grid.get_editor_property("Ghost")
print("CELLSIZE_RECHECK ghost", ghost.get_editor_property("relative_scale3d"))
