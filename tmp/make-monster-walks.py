"""Gives every walking gallery monster its own walk, fitted from the real Mixamo clips, on the spot, stepping at the game's speed.
Do not use the *_cc_Motion clips in /Game/Animation/Mixamo: all of them are Character Creator's 17.3 s calibration take, not walks."""
import unreal
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), "stop playing first"
TMP = "/Game/Monsters/_tmpWalks"; M = "/Game/Monsters/"; W = "/Game/Animation/Mixamo/Mixamo_%s_mixamo_Motion"; GAME_SPEED = 160.0
AT, EA, AL = unreal.AssetToolsHelpers.get_asset_tools(), unreal.EditorAssetLibrary, unreal.AnimationLibrary
SRC, TGT = unreal.RetargetSourceOrTarget.SOURCE, unreal.RetargetSourceOrTarget.TARGET
JOBS = [("Orcs/OrcWorker/SK_OrcWorker_Pickaxe", None, "orc_walk", 1.348), ("Orcs/Minion/Orc_Minion_Unreal", "Orcs/Minion/Rigs/IK_Orc_Minion_Unreal", "orc_walk", 1.033),
        ("Orcs/elite_orc", "Orcs/Rigs/IK_elite_orc1", "orc_walk", 1.211), ("Orcs/OrcBoss/Orc_Boss_unreal", "Orcs/OrcBoss/Rigs/IK_Orc_Boss_unreal", "orc_walk", 1.224),
        ("Fungal/FungalWorker/SK_FungalWorker_Pickaxe_v4", None, "mutant_walking", 2.376), ("Fungal/Fungal_Minion", "Fungal/Rigs/IK_Fungal_Minion", "mutant_walking", 1.904),
        ("Fungal/Fungal_Knight_v2/fungal_Knight_v3", "Fungal/Fungal_Knight_v2/Rigs/IK_fungal_Knight_v3", "mutant_walking", 1.247), ("Fungal/SK_FungalMyconidGolem", "Fungal/Rigs/IK_SK_FungalMyconidGolem", "mutant_walking", 1.499),
        ("Fungal/FungalQueen/Fungal_Queen", "Fungal/FungalQueen/Rigs/IK_Fungal_Queen", "standard_walk", 1.495),
        ("Undead/Worker/Undead_Worker", None, "zombie_walk", 1.627), ("Undead/Minion/Undead_Minion", "Undead/Minion/IK_Undead_Minion", "standard_walk", 1.062),
        ("Undead/mummy_v1", "Undead/Rigs/IK_mummy_v1", "orc_walk", 1.108), ("Undead/litch_v1", "Undead/Rigs/IK_litch_v1", "standard_walk", 1.49),
        ("Mutants/Worker/SK_MutantWorker_Pickaxe", None, "mutant_walking", 1.551), ("Mutants/Minion/Mutant_Minion_Unreal", "Mutants/Minion/Rigs/IK_Mutant_Minion_Unreal", "mutant_walking", 1.218),
        ("Mutants/Boss/Mutant_Boss", "Mutants/Boss/Rigs/IK_Mutant_Boss", "mutant_walking", 2.344)]
lich, lich_rig = EA.load_asset(M + "Undead/litch_v1"), EA.load_asset(M + "Undead/Rigs/IK_litch_v1")


def retarget(mesh, rig, clip, name):
    tp = f"{TMP}/RT_{name}"
    if EA.does_asset_exist(tp): EA.delete_asset(tp)
    rt = AT.create_asset(f"RT_{name}", TMP, unreal.IKRetargeter, unreal.IKRetargetFactory()); c = unreal.IKRetargeterController.get_controller(rt)
    c.set_ik_rig(SRC, lich_rig); c.set_ik_rig(TGT, rig); c.set_preview_mesh(SRC, lich); c.set_preview_mesh(TGT, mesh)
    c.remove_all_ops(); c.add_default_ops(); c.assign_ik_rig_to_all_ops(SRC, lich_rig); c.assign_ik_rig_to_all_ops(TGT, rig)
    c.auto_map_chains(unreal.AutoMapChainType.FUZZY, True); c.auto_align_all_bones(TGT)
    try: unreal.IKRetargetBatchOperation.duplicate_and_retarget([EA.find_asset_data(clip)], lich, mesh, rt, prefix=f"{name}_", target_path=TMP, use_source_path=False, include_referenced_assets=False, overwrite_existing_files=True)
    except RuntimeError as e:  # a model without the lich's toe and joint-helper bones complains about each one, but the clip is still made
        assert all("Unable to retrieve bone index" in l for l in str(e).splitlines() if l.strip()), e
    made = EA.load_asset(f"{TMP}/{name}_{clip.rsplit('/', 1)[1]}"); assert made, name
    return made, f"arm {c.get_source_chain('LeftArm')} leg {c.get_source_chain('LeftLeg')}"


for mesh_path, rig_path, clip, scale in JOBS:
    mesh = EA.load_asset(M + mesh_path); name = mesh.get_name(); final = f"{(M + mesh_path).rsplit('/', 1)[0]}/{name}_Walk"
    if EA.does_asset_exist(final): print("WALKS have", name); continue
    if rig_path: rig = EA.load_asset(M + rig_path); assert rig, rig_path
    else:
        rp = f"{TMP}/IK_{name}"
        if EA.does_asset_exist(rp): EA.delete_asset(rp)
        rig = AT.create_asset(f"IK_{name}", TMP, unreal.IKRigDefinition, unreal.IKRigDefinitionFactory()); k = unreal.IKRigController.get_controller(rig)
        k.set_skeletal_mesh(mesh); assert k.apply_auto_generated_retarget_definition(), name
    if mesh_path.endswith("litch_v1"): made, note = EA.duplicate_asset(W % clip, f"{TMP}/{name}_{clip}"), "copy"
    else: made, note = retarget(mesh, rig, W % clip, name)
    n = AL.get_num_frames(made); pose = lambda b, f: AL.get_bone_pose_for_frame(made, b, f, False)
    drift = lambda b: pose(b, n).translation - pose(b, 0).translation
    bone = max(("root", "pelvis"), key=lambda b: drift(b).length()); d = drift(bone); up = [pose(bone, f) for f in range(n + 1)]
    c = made.get_editor_property("controller"); c.open_bracket(unreal.Text("On the spot"))
    c.set_bone_track_keys(bone, [x.translation - d * (f / n) for f, x in enumerate(up)], [x.rotation for x in up], [x.scale3d for x in up]); c.close_bracket()
    speed = d.length() * scale / made.get_play_length(); rate = min(2.2, max(0.6, GAME_SPEED / speed)) if speed > 1 else 1.0
    made.set_editor_property("rate_scale", rate); made.set_editor_property("enable_root_motion", False)
    ok = EA.rename_asset(made.get_path_name().split(".")[0], final) and EA.save_asset(final, False)
    print("WALKS made", name, clip, ok, note, bone, "drift", round(d.length()), "->", round(drift(bone).length(), 1), "rate", round(rate, 2))
print("WALKS DONE")
