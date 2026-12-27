"""Rat_Run: the root bone lost the skeleton's 100x scale (metres vs cm). Puts it back. Safe to re-run."""
import unreal
P="/Game/Denizen/RatSwarm/Motion/Rat_Run"; an=unreal.load_asset(P); AL=unreal.AnimationLibrary; B="Bone_012"
if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(): raise RuntimeError("PIE running")
n=AL.get_num_frames(an)+1
t=[AL.get_bone_pose_for_frame(an,B,i,False) for i in range(n)]
unreal.log("RN before s%.3f t%s keys %d"%(t[0].scale3d.x,t[0].translation.to_tuple(),n))
if t[0].scale3d.x<50:
    c=an.get_editor_property("controller") if hasattr(an,"controller") else an.controller
    c.open_bracket("Rat_Run root scale",False)
    ok=c.set_bone_track_keys(B,[x.translation*100.0 for x in t],[x.rotation for x in t],[x.scale3d*100.0 for x in t],False)
    c.close_bracket(False); unreal.log("RN set %s"%ok)
    a=AL.get_bone_pose_for_frame(an,B,0,False); unreal.log("RN after s%.3f t%s len %s frames %s"%(a.scale3d.x,a.translation.to_tuple(),an.get_play_length(),AL.get_num_frames(an)))
    if ok and a.scale3d.x>50: unreal.log("RN saved %s"%unreal.EditorAssetLibrary.save_asset(P))
