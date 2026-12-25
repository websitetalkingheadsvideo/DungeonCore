"""Makes 4 detail levels for monster models that only have the full one. Add a path to MESHES and run again.
Left out on purpose, because Unreal cuts them far too much and they are light already: litch_v1, skeleton_v1,
mutant_worker_v2, dark_fairy_elite_v1, dark_fairy_Minion_v1, SK_FungalMyconidGolem."""
import unreal
K = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem); L = unreal.EditorAssetLibrary
MESHES = (
    "/Game/Monsters/EvilFairies/Worker/dark_fairy_worker",
    "/Game/Monsters/EvilFairies/Minion/dark_fairy_minion",
    "/Game/Monsters/EvilFairies/Elite/dark_fairy_elite",
    "/Game/Monsters/EvilFairies/dark_fairy_boss_v12",
    "/Game/Monsters/Fungal/FungalWorker/SK_FungalWorker_Pickaxe_v4",
    "/Game/Monsters/Fungal/Fungal_Minion",
    "/Game/Monsters/Fungal/Fungal_Knight_v2/fungal_Knight_v3",
    "/Game/Monsters/Fungal/FungalQueen/Fungal_Queen",
    "/Game/Monsters/Fungal/Fungal_Worker_v2",
    "/Game/Monsters/Mutants/Worker/SK_MutantWorker_Pickaxe",
    "/Game/Monsters/Mutants/Minion/Mutant_Minion_Unreal",
    "/Game/Monsters/Mutants/FleshMutantMonster/Meshes/SK_FleshMutantMonster",
    "/Game/Monsters/Mutants/Boss/Mutant_Boss",
    "/Game/Monsters/Mutants/MutantBoss/SK_MutantBoss",
    "/Game/Monsters/Orcs/OrcWorker/SK_OrcWorker_Pickaxe",
    "/Game/Monsters/Orcs/Minion/Orc_Minion_Unreal",
    "/Game/Monsters/Orcs/elite_orc",
    "/Game/Monsters/Orcs/OrcBoss/Orc_Boss_unreal",
    "/Game/Monsters/Undead/Worker/Undead_Worker",
    "/Game/Monsters/Undead/Minion/Undead_Minion",
    "/Game/Monsters/Undead/mummy_v1",
    "/Game/Monsters/Undead/Zombie",
    "/Game/Denizen/Golumn/Golumn",
)
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), "stop playing first"
BATCH = 2  # a few at a time so the editor is never locked up for long; run until it says ALL DONE
done = 0
for p in MESHES:
    if done == BATCH: break
    m = L.load_asset(p); n = lambda: [K.get_num_verts(m, i) for i in range(K.get_lod_count(m))]
    if K.get_lod_count(m) > 1: continue
    ok = K.regenerate_lod(m, 4, False, False); done += 1
    print("LODS", m.get_name(), "ok" if ok else "FAILED", n(), "saved", L.save_loaded_asset(m, False))
if not done: print("LODS ALL DONE", len(MESHES))
