import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

grid.call_method("RotateItemTo", (576, 1))
stairs = grid.get_editor_property("Stairs")
world_xf = stairs.get_instance_transform(0, True)
print("CELLSIZE_ROT world", world_xf.translation, world_xf.rotation.rotator(), world_xf.scale3d)
print("CELLSIZE_ROT on_cell", abs(world_xf.translation.x - 49700.0) < 1.0 and abs(world_xf.translation.y + 300.0) < 1.0)
print("CELLSIZE_ROT scale_ok", abs(world_xf.scale3d.x - 2.188) < 0.001)
