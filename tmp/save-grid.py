import unreal
print("SAVED", unreal.EditorAssetLibrary.save_asset("/Game/Monsters/Core/BP_DungeonGrid"))
E=unreal.EditorLoadingAndSavingUtils; print("UNSAVED",[str(p.get_name()) for p in list(E.get_dirty_content_packages())+list(E.get_dirty_map_packages())])
