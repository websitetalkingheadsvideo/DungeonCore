"""Turns on Nanite for the nine heavy store item models. Safe to run again. Originals: rig_backups/store-items_before-nanite."""
import unreal
S = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem); L = unreal.EditorAssetLibrary
ITEMS = ("spore_generator/Spore_Generator_Spore_Generator", "beam_trap/Prism_Beam_Trap_PrismBeamTrap", "gravity_well_trap/Gravity_Well_Trap_tmpq61u_eep_obj",
         "LootBait/Loot_Bait_Loot_Bait", "mana_generator/Mana_Generator_mana_generator", "PlateTrap/Plate_Trap_Plate_Trap",
         "drag_lattice/drag_lattice_unreal_SM", "mana_reservoir/mana_reservoir_unreal_SM", "siphon_font/siphon_font_unreal_SM")
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), "stop playing first"
for i in ITEMS:
    m = L.load_asset("/Game/Props/StoreItems/" + i); s = S.get_nanite_settings(m); before = m.get_num_triangles(0)
    if not s.get_editor_property("enabled"):
        s.set_editor_property("enabled", True); S.set_nanite_settings(m, s, True)
    print("NANITE", i.split("/")[1], before, "->", m.get_num_triangles(0), S.get_nanite_settings(m).get_editor_property("enabled"), "saved", L.save_loaded_asset(m, False))
