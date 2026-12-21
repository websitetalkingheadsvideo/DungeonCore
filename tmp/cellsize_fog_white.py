import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

mid = grid.get_editor_property("FogMID")
white = unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture")
mid.set_texture_parameter_value("FogMask", white)
print("CELLSIZE_FOGWHITE set", mid.get_texture_parameter_value("FogMask").get_name())
