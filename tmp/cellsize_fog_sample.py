import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

rt = grid.get_editor_property("FogRT")
print("CELLSIZE_FOGSAMP rt", rt.get_name() if rt else None, "size", rt.size_x if rt else None, rt.size_y if rt else None)
# Read a few pixels if the API exists
for xy in ((0, 0), (17, 17), (16, 16), (34, 34)):
    try:
        color = unreal.RenderingLibrary.read_render_target_pixel(world, rt, xy[0], xy[1])
        print("CELLSIZE_FOGSAMP px", xy, color)
    except Exception as exc:
        print("CELLSIZE_FOGSAMP read_fail", xy, type(exc).__name__, exc)
        break

fog = grid.get_editor_property("Fog")
fog.set_visibility(True, True)
mid = grid.get_editor_property("FogMID")
print("CELLSIZE_FOGSAMP mid", mid.get_name() if mid else None)
if mid:
    tex = mid.get_texture_parameter_value("FogMask")
    print("CELLSIZE_FOGSAMP mask_param", tex.get_name() if tex else None)
print("CELLSIZE_FOGSAMP fog_visible", fog.is_visible())
