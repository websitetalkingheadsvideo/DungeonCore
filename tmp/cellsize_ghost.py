import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

ghost = grid.get_editor_property("Ghost")
print("CELLSIZE_GHOST rel", ghost.get_editor_property("relative_scale3d"), ghost.get_world_scale())
fog = grid.get_editor_property("Fog")
print("CELLSIZE_GHOST fog_instances", fog.get_instance_count(), "visible", fog.is_visible())
print("CELLSIZE_GHOST fog_scale", fog.get_world_scale())
# local instance transform without component scale
stairs = grid.get_editor_property("Stairs")
if stairs.get_instance_count() > 0:
    local = stairs.get_instance_transform(0, False)
    world_xf = stairs.get_instance_transform(0, True)
    print("CELLSIZE_GHOST stair_local", local.translation, local.scale3d)
    print("CELLSIZE_GHOST stair_world", world_xf.translation, world_xf.scale3d)
print("CELLSIZE_GHOST stairs_comp", stairs.get_editor_property("relative_scale3d"), stairs.get_editor_property("relative_location"))
