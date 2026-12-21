import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
if world is None:
    raise RuntimeError("PIE world missing")

started = False
for widget in unreal.ObjectIterator(unreal.UserWidget):
    if widget.get_world() == world and "WBP_NewGame" in widget.get_class().get_name():
        widget.call_method("StartDungeon")
        started = True
        break
print("CELLSIZE_FINAL started", started)

grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break
if grid is None:
    raise RuntimeError("grid missing")

print("CELLSIZE_FINAL cell", grid.get_editor_property("CellSize"), "grid", grid.get_editor_property("GridSize"))
fog = grid.get_editor_property("Fog")
print("CELLSIZE_FINAL fog_instances", fog.get_instance_count(), "mat", fog.get_material(0).get_name() if fog.get_material(0) else None)
if fog.get_instance_count() > 0:
    xf = fog.get_instance_transform(0, True)
    print("CELLSIZE_FINAL fog_scale", xf.scale3d, "z", xf.translation.z)
print("CELLSIZE_FINAL stairs_comp", grid.get_editor_property("Stairs").get_editor_property("relative_scale3d"))
print("CELLSIZE_FINAL ghost", grid.get_editor_property("Ghost").get_editor_property("relative_scale3d"))
