"""Reimport AccuRIG FBX animations with snap-to-frame for Deserter + Surveyor."""
from __future__ import annotations

import unreal

JOBS = [
    {
        "fbx": r"D:/DungeonCore/Deserter_v2.Fbx",
        "dest": "/Game/Denizen/Deserter",
        "skeleton": "/Game/Denizen/Deserter/Deserter_v2_Skeleton.Deserter_v2_Skeleton",
        "anim_name": "Deserter_v2_Anim",
        "junk_mesh_name": "Deserter_v2",
    },
    {
        "fbx": r"D:/DungeonCore/Dwarven_Surveyor.Fbx",
        "dest": "/Game/Denizen/Dwarven_Surveyor",
        "skeleton": "/Game/Denizen/Dwarven_Surveyor/Dwarven_Surveyor_Skeleton.Dwarven_Surveyor_Skeleton",
        "anim_name": "Dwarven_Surveyor_Anim",
        "junk_mesh_name": "Dwarven_Surveyor",
    },
]


def import_anim_only(job: dict) -> dict:
    skeleton = unreal.load_asset(job["skeleton"])
    if skeleton is None:
        raise RuntimeError(f"Missing skeleton {job['skeleton']}")

    task = unreal.AssetImportTask()
    task.filename = job["fbx"]
    task.destination_path = job["dest"]
    task.destination_name = job["anim_name"]
    task.automated = True
    task.replace_existing = True
    task.save = True

    options = unreal.FbxImportUI()
    options.import_mesh = False
    options.import_as_skeletal = True
    options.import_animations = True
    options.import_materials = False
    options.import_textures = False
    options.skeleton = skeleton
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
    options.original_import_type = unreal.FBXImportType.FBXIT_ANIMATION

    anim_data = options.anim_sequence_import_data
    anim_data.set_editor_property("import_meshes_in_bone_hierarchy", False)
    # Snap non-aligned AccuRIG clip lengths (5.671s @ 60fps) to frame borders.
    if hasattr(anim_data, "set_editor_property"):
        for prop in (
            "bSnapToClosestFrameBoundary",
            "snap_to_closest_frame_boundary",
        ):
            try:
                anim_data.set_editor_property(prop, True)
                break
            except Exception:
                continue

    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    imported = [str(p) for p in (task.imported_object_paths or [])]
    # SkeletalMeshTools / FBX may still drop a mesh next to the clip — delete junk
    # only if it is a *new* duplicate name collision; keep the real mesh.
    out = {
        "fbx": job["fbx"],
        "imported": imported,
        "anim_exists": unreal.EditorAssetLibrary.does_asset_exist(
            f"{job['dest']}/{job['anim_name']}"
        ),
    }
    return out


def run() -> dict:
    results = [import_anim_only(job) for job in JOBS]
    return {"results": results}


result = run()
print(result)
result
