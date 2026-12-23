"""In PIE: print mana, limit and regen."""
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor):
    if "BP_DungeonGrid" in a.get_class().get_name():
        print("MANA", *(a.get_editor_property(p) for p in ("Mana", "MaxMana", "ManaRegen")))
