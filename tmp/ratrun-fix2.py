"""Rat_Run: turn it to face +X like the rest pose, feet on the floor, centred on the actor. Safe to re-run."""
import unreal
P="/Game/Denizen/RatSwarm/Motion/Rat_Run"; an=unreal.load_asset(P); AL=unreal.AnimationLibrary; B="Bone_012"; M=unreal.MathLibrary; X=unreal.AnimPoseExtensions
sk=unreal.load_asset("/Game/Denizen/RatSwarm/Rat"); o=unreal.AnimPoseEvaluationOptions(); o.set_editor_property("optional_skeletal_mesh",sk)
def look(tag):
    zs=[];h=None
    for f in range(16):
        p=X.get_anim_pose_at_frame(an,f,o); zs+=[X.get_bone_pose(p,b,unreal.AnimPoseSpaces.WORLD).translation.z for b in ("Bone_007_end","Bone_008_end","Bone_009_end","Bone_010_end")]
        if f==0: h=[round(X.get_bone_pose(p,b,unreal.AnimPoseSpaces.WORLD).translation.x,1) for b in ("Bone_002_end","Bone_006_end")]
    unreal.log("RN %s lowest foot %.2f, head x %s tail x %s"%(tag,min(zs),h[0],h[1])); return min(zs),h
z,h=look("before")
if h[0]<h[1]:
    n=AL.get_num_frames(an)+1; T=unreal.Transform(location=unreal.Vector(22.3,0,1.5-z),rotation=unreal.Rotator(roll=0,pitch=0,yaw=180))
    t=[M.compose_transforms(AL.get_bone_pose_for_frame(an,B,i,False),T) for i in range(n)]
    c=an.controller; ok=c.set_bone_track_keys(B,[x.translation for x in t],[x.rotation for x in t],[x.scale3d for x in t],False); look("after"); unreal.log("RN set %s saved %s"%(ok,unreal.EditorAssetLibrary.save_asset(P)))
