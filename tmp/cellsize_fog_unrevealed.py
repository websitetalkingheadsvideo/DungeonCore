import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

revealed = list(grid.get_editor_property("Revealed"))
grid_size = int(grid.get_editor_property("GridSize"))
hidden = None
for i, flag in enumerate(revealed):
    if not flag:
        hidden = i
        break
print("CELLSIZE_FOGHID hidden_idx", hidden, "revealed_count", sum(1 for v in revealed if v), "total", len(revealed))
rt = grid.get_editor_property("FogRT")
if hidden is not None:
    x = hidden % grid_size
    y = hidden // grid_size
    color = unreal.RenderingLibrary.read_render_target_pixel(world, rt, x, y)
    print("CELLSIZE_FOGHID hidden_px", x, y, color)
core = int(grid.get_editor_property("CoreCell"))
print("CELLSIZE_FOGHID core_revealed", revealed[core])
fog = grid.get_editor_property("Fog")
print("CELLSIZE_FOGHID mat", fog.get_material(0).get_name())
