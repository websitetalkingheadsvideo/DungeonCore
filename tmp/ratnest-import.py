"""Headless import of the Rat nest cave rock into /Game/Environments/RatNest."""
import unreal
L=unreal.load_asset; ROOT="/Game/Environments/RatNest"
import sys
NAMES=("SM_RatNest_Burrow",)   # was ("SM_RatNest_Cave","SM_RatNest_Roof")
ROCK=L("/Game/Environments/Scene_OldMine/Assets/Megascans/Surfaces/Wall_Mine_Rock_01/MI_Wall_Mine_Rock_01_A")
DIRT=L("/Game/Environments/SoulCave/Environment/Materials/Rocks/MI_Cave_Ground_MASTER")
for n in NAMES:
    ui=unreal.FbxImportUI(); ui.import_mesh=True; ui.import_as_skeletal=False; ui.import_materials=False; ui.import_textures=False
    ui.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
    d=ui.static_mesh_import_data; d.combine_meshes=True; d.auto_generate_collision=False; d.generate_lightmap_u_vs=False
    d.set_editor_property("normal_import_method",unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    t=unreal.AssetImportTask(); t.filename="E:/Dungeon Core/imports/blender/RatNest/%s.glb"%n; t.destination_path=ROOT; t.destination_name=n
    t.automated=True; t.replace_existing=True; t.save=False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    unreal.log("RN imported %s"%list(t.imported_object_paths))
for n in NAMES:
    src="%s/%s/StaticMeshes/%s"%(ROOT,n,n)
    if unreal.EditorAssetLibrary.does_asset_exist(src): unreal.EditorAssetLibrary.rename_asset(src,ROOT+"/"+n)
for n in NAMES:
    a=L(ROOT+"/"+n)
    if not a: unreal.log("RN MISSING "+n); continue
    unreal.log("RN %s slots %s"%(n,[str(s.material_slot_name) for s in a.static_materials]))
    for i,s in enumerate(a.static_materials): a.set_material(i,DIRT if "irt" in str(s.material_slot_name) else ROCK)
    ns=a.get_editor_property("nanite_settings"); ns.enabled=True; a.set_editor_property("nanite_settings",ns)
    a.get_editor_property("body_setup").set_editor_property("collision_trace_flag",unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    unreal.EditorAssetLibrary.save_asset(ROOT+"/"+n,False)
    b=a.get_bounding_box(); unreal.log("RN %s min %s max %s tris %s"%(n,b.min,b.max,a.get_num_triangles(0)))
