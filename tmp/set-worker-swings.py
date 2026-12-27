"""Tells BP_DungeonGrid how each family's workers work: the clips from make-worker-swings.py and how far ahead each tool lands on a wall."""
import unreal
A, B, M = unreal.EditorAssetLibrary, unreal.BlueprintEditorLibrary, "/Game/Monsters/"
# wall swing, floor swing, reach in the game (the reach make-worker-swings.py prints, times the monster's size). Spiders have no tool, so they fidget.
SWINGS = [("Orcs/OrcWorker/SK_OrcWorker_Pickaxe_MineWall", "Orcs/OrcWorker/SK_OrcWorker_Pickaxe_MineFloor", 76.0), ("EvilFairies/Worker/dark_fairy_worker_MineWall", "EvilFairies/Worker/dark_fairy_worker_MineFloor", 79.0),
          ("Fungal/FungalWorker/SK_FungalWorker_Pickaxe_v4_MineWall", "Fungal/FungalWorker/SK_FungalWorker_Pickaxe_v4_MineFloor", 114.0), ("Spiders/Argiope_v3_Anim_Argiope_001_idle_2", "Spiders/Argiope_v3_Anim_Argiope_001_idle_2", 90.0),
          ("Undead/Worker/Undead_Worker_MineWall", "Undead/Worker/Undead_Worker_MineFloor", 87.0), ("Mutants/Worker/SK_MutantWorker_Pickaxe_MineWall", "Mutants/Worker/SK_MutantWorker_Pickaxe_MineFloor", 75.0)]
bp = A.load_asset(M + "Core/BP_DungeonGrid")
kind = B.get_array_type(B.get_struct_type(unreal.DungeonWorkSwing.static_struct()))
print("WORK variable", B.add_member_variable(bp, "WorkSwings", kind)); B.compile_blueprint(bp)
rows = []
for wall, floor, reach in SWINGS:
    r = unreal.DungeonWorkSwing(); r.wall, r.floor, r.reach = A.load_asset(M + wall), A.load_asset(M + floor), reach; assert r.wall and r.floor, wall; rows.append(r)
d = unreal.get_default_object(bp.generated_class()); d.modify(); d.set_editor_property("WorkSwings", rows); B.compile_blueprint(bp)
d = unreal.get_default_object(bp.generated_class()); print("WORK set", [(r.wall.get_name(), r.reach) for r in d.get_editor_property("WorkSwings")], A.save_loaded_asset(bp, False))
