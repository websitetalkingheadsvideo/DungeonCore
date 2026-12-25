"""Points the game's monster slots at the models in L_MonsterTierGallery, with their animations and sizes. Safe to run again."""
import unreal
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), "stop playing first"
A = unreal.EditorAssetLibrary; M = "/Game/Monsters/"
F = "EvilFairies/"; SP = "Spiders/"
SLOTS = [  # model, idle, walk, gallery size: Worker, Minion, Elite, Boss per family. Walks come from make-monster-walks.py.
    # The fairies hover, so they hover along too.
    ("Orcs/OrcWorker/SK_OrcWorker_Pickaxe", "Orcs/OrcWorker/SK_OrcWorker_Pickaxe_Anim", "Orcs/OrcWorker/SK_OrcWorker_Pickaxe_Walk", 1.348),
    ("Orcs/Minion/Orc_Minion_Unreal", "Orcs/Minion/Orc_Minion_Unreal_Idle", "Orcs/Minion/Orc_Minion_Unreal_Walk", 1.033),
    ("Orcs/elite_orc", "Orcs/Retargeted_Anims/anim_Idle_elite_orc", "Orcs/elite_orc_Walk", 1.211),
    ("Orcs/OrcBoss/Orc_Boss_unreal", "Orcs/Retargeted_Anims/anim_Idle_Orc_Boss_unreal", "Orcs/OrcBoss/Orc_Boss_unreal_Walk", 1.224),
    (F + "Worker/dark_fairy_worker", F + "Worker/dark_fairy_worker_Anim", F + "Worker/dark_fairy_worker_Anim", 0.837),
    (F + "Minion/dark_fairy_minion", F + "Minion/dark_fairy_minion_Anim", F + "Minion/dark_fairy_minion_Anim", 1.496),
    (F + "Elite/dark_fairy_elite", F + "Elite/dark_fairy_elite_Anim", F + "Elite/dark_fairy_elite_Anim", 1.735),
    (F + "dark_fairy_boss_v12", F + "_AnimImport10/tmp_hover_v34_Anim", F + "_AnimImport10/tmp_hover_v34_Anim", 1.0),
    ("Fungal/FungalWorker/SK_FungalWorker_Pickaxe_v4", "Fungal/FungalWorker/SK_FungalWorker_Pickaxe_Anim", "Fungal/FungalWorker/SK_FungalWorker_Pickaxe_v4_Walk", 2.376),
    ("Fungal/Fungal_Minion", "Fungal/Retargeted_Anims/anim_Idle_Fungal_Minion", "Fungal/Fungal_Minion_Walk", 1.904),
    ("Fungal/Fungal_Knight_v2/fungal_Knight_v3", "Fungal/Retargeted_Anims/anim_Idle_fungal_Knight_v3", "Fungal/Fungal_Knight_v2/fungal_Knight_v3_Walk", 1.247),
    ("Fungal/SK_FungalMyconidGolem", "Fungal/Retargeted_Anims/anim_Idle_SK_FungalMyconidGolem", "Fungal/SK_FungalMyconidGolem_Walk", 1.499),
    (SP + "Argiope_v3", SP + "Argiope_v3_Anim_Argiope_001_idle", SP + "Argiope_v3_Anim_Argiope_001_walk", 1.5),
    (SP + "Blue_Tarantula_v3", SP + "Blue_Tarantula_v3_Anim_Blue_Tarantula_idle", SP + "Blue_Tarantula_v3_Anim_Blue_Tarantula_walk", 1.5),
    (SP + "Karakurt", SP + "Karakurt_Anim_Armature_002_idle", SP + "Karakurt_Anim_Armature_002_walk", 2.5),
    (SP + "Tarantula", SP + "Tarantula_Anim_Armature_007_idle", SP + "Tarantula_Anim_Armature_007_walk", 2.2),
    ("Undead/Worker/Undead_Worker", "Undead/Worker/Undead_Worker_Anim", "Undead/Worker/Undead_Worker_Walk", 1.627),
    ("Undead/Minion/Undead_Minion", "Undead/Minion/anim_Idle_Undead_Minion", "Undead/Minion/Undead_Minion_Walk", 1.062),
    ("Undead/mummy_v1", "Undead/Retargeted_Anims/anim_Idle_mummy", "Undead/mummy_v1_Walk", 1.108),
    ("Undead/litch_v1", "Undead/Retargeted_Anims/anim_Idle_litch", "Undead/litch_v1_Walk", 1.49),
    ("Mutants/Worker/SK_MutantWorker_Pickaxe", "Mutants/Worker/SK_MutantWorker_Pickaxe_Anim", "Mutants/Worker/SK_MutantWorker_Pickaxe_Walk", 1.551),
    ("Mutants/Minion/Mutant_Minion_Unreal", "Mutants/Retargeted_Anims/anim_Idle_Mutant_Minion_Unreal", "Mutants/Minion/Mutant_Minion_Unreal_Walk", 1.218),
    ("Mutants/FleshMutantMonster/Meshes/SK_FleshMutantMonster", "Mutants/FleshMutantMonster/Demo/Retargeted_Anims/Idle/AS_Idle", "Mutants/FleshMutantMonster/Demo/Retargeted_Anims/Walk/AS_Walk_Fwd", 1.0),
    ("Mutants/Boss/Mutant_Boss", "Mutants/Retargeted_Anims/anim_Idle_Mutant_Boss", "Mutants/Boss/Mutant_Boss_Walk", 2.344),
]
YAW = [-90.0 if 12 <= i < 16 else 90.0 for i in range(24)]  # the spiders are modeled facing the other way
HEROES = [1.0, 1.079, 1.495, 2.4, 1.0, 1.076]


def load(p):
    a = A.load_asset(p if p.startswith("/Game/") else M + p); assert a, p; return a


bp = load("Core/BP_DungeonGrid"); d = unreal.get_default_object(bp.generated_class())
meshes, idles, walks = (list(d.get_editor_property(k)) for k in ("MonsterMeshes", "MonsterIdles", "MonsterWalks"))
assert len(SLOTS) == len(meshes) == 24
for i, (m, idle, walk, _) in enumerate(SLOTS):
    meshes[i] = load(m)
    if idle: idles[i] = load(idle)
    if walk: walks[i] = load(walk)
d.modify()
for k, v in (("MonsterMeshes", meshes), ("MonsterIdles", idles), ("MonsterWalks", walks), ("MonsterScales", [s[3] for s in SLOTS]), ("HeroScales", HEROES), ("MonsterYaw", YAW)): d.set_editor_property(k, v)
unreal.BlueprintEditorLibrary.compile_blueprint(bp); d = unreal.get_default_object(bp.generated_class())
ok = [x.get_name() for x in d.get_editor_property("MonsterMeshes")] == [s[0].split("/")[-1] for s in SLOTS] and len(d.get_editor_property("MonsterScales")) == 24
heroes = list(d.get_editor_property("RandomWalks")); heroes[2] = load("Fungal/FungalQueen/Fungal_Queen_Walk"); d.set_editor_property("RandomWalks", heroes)
print("SLOTS set", ok, "saved", ok and A.save_loaded_asset(bp, False))
