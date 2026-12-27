"""Saves BP_DungeonGrid and closes the editor, only if nothing else is unsaved and nobody is playing."""
import unreal
E=unreal.EditorLoadingAndSavingUtils; U=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
if U.get_game_world(): print("RN playing, left open")
else:
    unreal.EditorAssetLibrary.save_asset("/Game/Monsters/Core/BP_DungeonGrid")
    d=[str(p.get_name()) for p in list(E.get_dirty_content_packages())+list(E.get_dirty_map_packages())]; print("RN unsaved",d)
    if not d: unreal.SystemLibrary.quit_editor(); print("RN closing")
