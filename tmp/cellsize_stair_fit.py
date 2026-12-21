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
room_ids = list(grid.get_editor_property("RoomId"))
placed = list(grid.get_editor_property("Placed"))
center = (grid_size * grid_size - 1) // 2
print("CELLSIZE_FIT cell", cell, "mana", grid.get_editor_property("Mana"))

target = None
for y in range(grid_size):
    for x in range(grid_size):
        idx = y * grid_size + x
        if room_ids[idx] > 0 and placed[idx] == 0 and idx != center:
            target = (x, y, idx)
            break
    if target is not None:
        break
print("CELLSIZE_FIT target", target)
if target is None:
    raise RuntimeError("no room square")

grid.call_method("StoreDragStart", (16,))
x, y, idx = target
grid.call_method("TryPlace", (x, y))
placed_after = list(grid.get_editor_property("Placed"))
print("CELLSIZE_FIT placed", placed_after[idx], "status", grid.get_editor_property("StatusMsg"))

stairs = grid.get_editor_property("Stairs")
item_inst = list(grid.get_editor_property("ItemInst"))
inst = item_inst[idx]
xf = stairs.get_instance_transform(inst, True)
print("CELLSIZE_FIT inst", inst, "loc", xf.translation, "scale", xf.scale3d)

mesh = stairs.get_editor_property("static_mesh")
bounds = mesh.get_bounds()
extent = bounds.box_extent
print("CELLSIZE_FIT mesh_extent", extent)
world_run = max(extent.x, extent.y) * 2.0 * float(xf.scale3d.x) * float(stairs.get_editor_property("relative_scale3d").x)
print("CELLSIZE_FIT world_long", world_run, "fits", world_run <= cell)
