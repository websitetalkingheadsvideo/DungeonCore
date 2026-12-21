import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

fog = grid.get_editor_property("Fog")
mesh = fog.get_editor_property("static_mesh")
print("CELLSIZE_FOGMAT mesh", mesh.get_name() if mesh else None)
print("CELLSIZE_FOGMAT comp_mat", fog.get_material(0).get_path_name() if fog.get_material(0) else None)
print("CELLSIZE_FOGMAT num_mats", fog.get_num_materials())
# Bright unlit material so a material swap is obvious
red = unreal.load_asset("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")
print("CELLSIZE_FOGMAT loaded", red.get_name() if red else None)
fog.set_material(0, red)
fog.set_visibility(True, True)
print("CELLSIZE_FOGMAT now", fog.get_material(0).get_name() if fog.get_material(0) else None)
