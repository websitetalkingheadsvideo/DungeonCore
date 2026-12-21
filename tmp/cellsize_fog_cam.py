import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

cam = grid.get_editor_property("Camera")
print("CELLSIZE_FOG cam_world", cam.get_world_location(), cam.get_world_rotation())
print("CELLSIZE_FOG camdist", grid.get_editor_property("CamDist"), "pitch", grid.get_editor_property("CamPitch"), "pivot", grid.get_editor_property("CamPivot"))
fog = grid.get_editor_property("Fog")
print("CELLSIZE_FOG instances", fog.get_instance_count(), "visible", fog.is_visible())
if fog.get_instance_count() > 0:
    xf = fog.get_instance_transform(0, True)
    print("CELLSIZE_FOG plane", xf.translation, xf.scale3d)
revealed = list(grid.get_editor_property("Revealed"))
core = int(grid.get_editor_property("CoreCell"))
print("CELLSIZE_FOG core", core, "revealed", revealed[core] if core < len(revealed) else None, "count", sum(1 for v in revealed if v))
mat = fog.get_material(0)
print("CELLSIZE_FOG mat", mat.get_name() if mat else None)
