import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

grid_size = int(grid.get_editor_property("GridSize"))
room_ids = list(grid.get_editor_property("RoomId"))
placed = list(grid.get_editor_property("Placed"))
center = (grid_size * grid_size - 1) // 2
target = None
for y in range(grid_size):
    for x in range(grid_size):
        idx = y * grid_size + x
        occupied = placed[idx] if idx < len(placed) else 0
        if room_ids[idx] > 0 and occupied == 0 and idx != center:
            target = (x, y, idx)
            break
    if target is not None:
        break
print("CELLSIZE_VIEW target", target)
grid.call_method("StoreDragStart", (16,))
grid.call_method("TryPlace", (target[0], target[1]))
stairs = grid.get_editor_property("Stairs")
xf = stairs.get_instance_transform(0, True)
print("CELLSIZE_VIEW stair", xf.translation, xf.scale3d)
print("CELLSIZE_VIEW placed", list(grid.get_editor_property("Placed"))[target[2]])
