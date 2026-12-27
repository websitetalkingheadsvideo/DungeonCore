import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
print("STAND", [(c.skeletal_mesh_asset.get_name() if hasattr(c,'skeletal_mesh_asset') else '', round(c.get_world_location().z - grid.get_actor_location().z, 1)) for c in grid.get_editor_property("MonsterComps")])
