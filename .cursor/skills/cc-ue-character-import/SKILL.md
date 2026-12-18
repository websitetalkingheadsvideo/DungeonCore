---
name: cc-ue-character-import
description: >-
  Import Character Creator (CC) FBX characters into Dungeon Core Unreal
  (/Game/Denizen/ or similar) with the correct UE5 skeleton and TempMotion
  idle. Use when importing a CC export, dwarfs/denizens from D:\DungeonCore,
  wiring gallery idle playback, or when a CC character is T-pose, collapsed,
  or mangled in UE. Do not use Blender to author or fix CC animations.
---

# Character Creator → Unreal import

CC exports the mesh **and** the idle. Animations are **never** authored or
“fixed” in Blender. Blender is only allowed for a **read-only** FBX sniff
(bones / action names) before import.

After import, placement/tags/lights → [gallery-slot](../gallery-slot/SKILL.md).

## Hard gate — verify the FBX before any UE work

Open the newest export under `D:\DungeonCore` (or the path the user names).
**Refuse to import** until both checks pass:

| Check | Good (import) | Bad (stop — ask user to re-export from CC) |
| --- | --- | --- |
| Skeleton | Root bone `root`, then `pelvis` / `spine_01`… (UE5 profile) | `RL_BoneRoot`, `CC_Base_Hip`… (Classic AccuRIG) |
| Idle clip | Action name contains `TempMotion` | `Calibration`, `Scene`, or no motion clip |

Quick Blender sniff (delete imported objects after; do **not** re-export anim):

```python
# peek only — no export, no bake, no strip curves
bpy.ops.import_scene.fbx(filepath=PATH, use_image_search=False)
arm = next(o for o in bpy.context.scene.objects if o.type == 'ARMATURE')
root = arm.data.bones[0].name
actions = [a.name for a in bpy.data.actions]
# require: root == 'root' and any('TempMotion' in n for n in actions)
```

If the gate fails: **stop**. Tell the user to re-export in Character Creator with
**Unreal Engine 5** target profile and a **TempMotion** idle. Do not Blender-patch,
strip hip curves, bake, or invent a substitute idle.

## Import (same path as Leader / Prospector / Prospector3)

1. Stop PIE if running.
2. `SkeletalMeshTools.import_file`:
   - `folder_path`: `/Game/Denizen/<CharacterName>/`
   - `asset_name`: versioned name if replacing (`…_v3`)
   - `source_file`: absolute path to the CC `.Fbx`
   - `import_materials`: true, `import_textures`: true
   - `import_animations`: true, `create_physics_asset`: false
3. Confirm assets: `SkeletalMesh`, `Skeleton`, `AnimSequence`.
4. Bones on the mesh start with `root` (not `RL_BoneRoot`).
5. Move the AnimSequence to `/Game/Denizen/<CharacterName>/Motion/<Name>` if it
   landed next to the mesh (`AssetTools.move`).
6. Delete any junk SkeletalMesh created beside an anim-only reimport.

## Wire gallery / level actor

On the `SkeletalMeshComponent`:

- `SkeletalMeshAsset` → new mesh
- `AnimationMode` = `AnimationSingleNode`
- `AnimationData.animToPlay` → soft path with asset name twice  
  (`/Game/.../Clip.Clip`)
- `bSavedLooping` = true, `bSavedPlaying` = true

`ObjectTools.set_properties` takes `values` as a **JSON string**, not a nested
`properties` object.

Save the level via `AssetTools.save_assets` on the map path (actors in
`L_DenizensGallery` are not external — `save_actor` fails).

## Height / scale

CC dwarfs are often short (~85–100 cm body). Match peers with **actor scale**,
not Blender mesh rescale.

- Measure **mesh** bounds (or body crown), not `get_actor_bounds` alone —
  raised pickaxes inflate actor max Z.
- Scale = `peer_mesh_height / this_mesh_height` (Leader mesh ~135 cm is the
  usual dwarf peer).
- Keep mesh + anim in the same unit space; never apply armature scale in
  Blender and re-export the idle.

## Forbidden (learned the hard way)

- Using Blender to create, bake, strip, or re-export CC idles for UE
- Importing Classic AccuRIG (`RL_BoneRoot`) clips onto a gallery actor and
  “debugging” the collapse for hours
- Playing `Calibration` (or AccuRIG `Scene`) — collapses / T-poses in UE
- Clearing `animToPlay` and calling T-pose “done”
- Scaling the FBX in Blender (`FBX_SCALE_ALL` / applied armature scale) to fix
  height — breaks anim binding; use actor scale instead

## Done checklist

```
- [ ] FBX gate: root + TempMotion
- [ ] Imported mesh/skeleton/anim under /Game/Denizen/<Name>/
- [ ] Anim in Motion/, playing on actor, looping
- [ ] Height matches peer via actor scale
- [ ] Viewport/thumb: idle pose, not T-pose, not floor pile
- [ ] Level saved
- [ ] If gallery slot: gallery-slot tags/label/light
```
