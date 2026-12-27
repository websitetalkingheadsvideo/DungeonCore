"""Merges the nest pile of L_RatNest (leaves, sticks, bones on it) into SM_RatNest_Pile for the dungeon. Leaves the map alone."""
import unreal
A=unreal.get_editor_subsystem(unreal.EditorActorSubsystem); P="/Game/Environments/RatNest/SM_RatNest_Pile"
if "L_RatNest" not in unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_path_name(): raise RuntimeError("open L_RatNest")
acts=[a for a in A.get_all_level_actors() if str(a.get_folder_path())=="RatNest/Nest" or (str(a.get_folder_path())=="RatNest/Bones" and (a.get_actor_location()-unreal.Vector(0,45,0)).length()<125)]
o=unreal.MergeStaticMeshActorsOptions(); o.set_editor_property("base_package_name",P); o.set_editor_property("destroy_source_actors",False); o.set_editor_property("spawn_merged_actor",False)
s=o.get_editor_property("mesh_merging_settings"); pt=[getattr(unreal,n) for n in dir(unreal) if "MergePivot" in n or "MergingPivot" in n or n=="MeshMergePivotType"]; unreal.log("RN pivots %s %s"%(pt,[x for x in dir(pt[0]) if x.isupper()] if pt else type(s.get_editor_property("pivot_type"))))
e=type(s.get_editor_property("pivot_type")); s.set_editor_property("pivot_type",[getattr(e,x) for x in dir(e) if x.isupper() and "CUSTOM" in x][0]); s.set_editor_property("custom_pivot_location",unreal.Vector(0,45,0)); s.set_editor_property("merge_materials",False); s.set_editor_property("merge_physics_data",False); o.set_editor_property("mesh_merging_settings",s)
o.set_editor_property("base_package_name","/Game/Environments/RatNest/RatNest_Pile")   # Unreal adds the SM_
r=unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem).merge_static_mesh_actors(acts,o)
m=unreal.load_asset(P); b=m.get_bounding_box(); unreal.log("RN merged %d -> %s min %s max %s tris %d slots %s"%(len(acts),r,b.min.to_tuple(),b.max.to_tuple(),m.get_num_triangles(0),[x.material_interface.get_name() for x in m.static_materials]))
unreal.EditorAssetLibrary.save_asset(P)
