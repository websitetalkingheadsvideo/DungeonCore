import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

grid.set_actor_tick_enabled(False)
camera = grid.get_editor_property("Camera")
stairs = grid.get_editor_property("Stairs")
xform = stairs.get_instance_transform(0, True)
print("STAIR_CAM mesh", xform.translation, xform.rotation, xform.scale3d)
target = unreal.Vector(xform.translation.x, xform.translation.y, 40.0)
cam_loc = unreal.Vector(target.x + 180.0, target.y + 180.0, 220.0)
look = unreal.MathLibrary.find_look_at_rotation(cam_loc, target)
camera.set_world_location_and_rotation(cam_loc, look, False, False)
print("STAIR_CAM close", camera.get_world_location(), camera.get_world_rotation())
