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

print("STAIR_PLACE mana", grid.get_editor_property("Mana"))
started = grid.call_method("StoreDragStart", (16,))
print("STAIR_PLACE drag_start", started, "selected", grid.get_editor_property("SelectedItem"))

room_ids = list(grid.get_editor_property("RoomId"))
placed = list(grid.get_editor_property("Placed"))
grid_size = int(grid.get_editor_property("GridSize"))
center = (grid_size * grid_size - 1) // 2
print("STAIR_PLACE grid_size", grid_size, "center", center)

target = None
for y in range(grid_size):
    for x in range(grid_size):
        idx = y * grid_size + x
        if room_ids[idx] > 0 and placed[idx] == 0 and idx != center:
            target = (x, y, idx)
            break
    if target is not None:
        break

print("STAIR_PLACE target", target)
if target is None:
    raise RuntimeError("No empty room square found")

x, y, idx = target
grid.call_method("TryPlace", (x, y))
placed_after = list(grid.get_editor_property("Placed"))
mana_after = grid.get_editor_property("Mana")
stairs = grid.get_editor_property("Stairs")
print("STAIR_PLACE placed", placed_after[idx], "mana", mana_after, "instances", stairs.get_instance_count())

item_inst = list(grid.get_editor_property("ItemInst"))
print("STAIR_PLACE item_inst", item_inst[idx] if idx < len(item_inst) else None)

if placed_after[idx] == 17:
    loc_before = stairs.get_instance_transform(item_inst[idx], True)
    print("STAIR_PLACE inst_before", loc_before)
    grid.call_method("RotateItemTo", (idx, 1))
    yaws = list(grid.get_editor_property("ItemYaw"))
    print("STAIR_PLACE yaw_after_rotate", yaws[idx] if idx < len(yaws) else None)
    loc_after = stairs.get_instance_transform(item_inst[idx], True)
    print("STAIR_PLACE inst_after", loc_after)
else:
    print("STAIR_PLACE status", grid.get_editor_property("StatusMsg"))
