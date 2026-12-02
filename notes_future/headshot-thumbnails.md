# Monster headshot thumbnails - how they were made

512x512 PNG head-and-shoulders renders of every gallery exhibit, rendered from the open
level `L_MonsterTierGallery` with an editor script. Nothing is created in Content - the
files are on disk only.

- Output: `E:/Dungeon Core/images/headshots/<ActorLabel>.png`
- Script: `DungeonCore/Content/Python/headshot_capture.py`
- Run: `import headshot_capture; headshot_capture.capture_all(light_scale=0.10)`
  (needs the editor connected, PIE stopped)

Shipped set: 30 files, 30 distinct md5.

## Five things that mattered (every one of them was a bug)

1. **Never use an sRGB render target.** `SCS_FINAL_COLOR_LDR` already outputs
   display-encoded colour; writing it into `RTF_RGBA8_SRGB` encodes it twice and the
   character looks blown out no matter what the lights do. Use `RTF_RGBA8`.
   This was 100% of the "lighting is blown out" complaint - the level was never too bright.
   Face mean went #E2DCC3 -> #B2A881 from this one change, before touching a light.

2. **Do not chase exposure on this capture path.** `PP_Gallery` (unbound, blend 1.0,
   auto-exposure min=max=7.0) and the capture component's own `post_process_settings`
   (`AEM_MANUAL` bias -2/-4/-6, `AEM_HISTOGRAM` clamped EV 8/10/12/14, `color_gain` 0.3,
   `post_process_blend_weight` 0/1) all produced *pixel-identical* output. Neither the
   volume nor the component PP reaches this render. Hours went into this; skip it.

3. **Dim the real lights instead, then restore them.** Every `LightComponent` in the level
   is scaled for the duration of the capture and restored in a `finally`. 34 lights.
   25% was still too hot; **10% is what shipped**. Undead_* go near-black at 10%, which is
   correct - their material is near-black.

4. **Frame from a bone; derive the camera distance from the frame size.** The camera is
   always placed on the +Y side of the exhibit (all rows face +Y - never use the actor
   forward vector; every spider is yaw -180). Distance is capped at 150 cm and the FOV is
   then recomputed from the distance actually used, so the framing is identical wherever
   the camera lands. Without the cap, a 2.34-scale exhibit pushed the camera 198 cm back
   *into the rock backdrop* and rendered a wall.

5. **`export_render_target` writes the filename verbatim** - it does not append `.png`.
   Pass it explicitly, and give every variant a unique name.

## Framing maths

```
FOV_BASE   = 25 deg          # only used to pick the distance
dist       = (frame/2) / tan(FOV_BASE/2)
dist       = min(dist, 150)  # camera never leaves the room
fov        = 2*atan((frame/2)/dist)   # framing preserved at the capped distance
```

Humanoids (23 of 30 exhibits):

```
bone    = "head"                       # EXACT name match; Sevarog has head_cloth_* bones
rel     = headWorldZ - actorLocationZ  # actor scale varies 0.84-2.50
head_h  = rel * 0.28
frame   = head_h * 1.50                # skull to chin fills the frame, ears clear
lift    = head_h * 0.06                # aim slightly above the bone: the head's centre
```

Spiders (Argiope_v3, 5 exhibits) - **the rig has no head bone**. `body` is the ABDOMEN;
aiming at it renders the abdomen dome, which is not a headshot. The prosoma/eye cluster was
located by measurement, relative to the `body` bone:

```
sc      = actorScaleZ / 1.5            # spiders run 1.5-2.4
aim     = bodyWorldPos + (0, +22*sc, -2.6*sc)   # forward along +Y, slightly below
frame   = 28 * sc                      # fixed 28 was too tight on a 2.4-scale hero
```

Static meshes (store items - not yet done): there is no bone at all, so frame the mesh
bounds instead of a head: `frame = boundsZ*2 * 1.15`, `lift = bounds centre - actor origin`.

## Capture wiring

```
SkeletalMeshActor / Exhibit
  -> bone -> world position (comp.get_socket_location(name))
  -> target = anchor + (0,0,lift)
  -> camera at (target.x, target.y + dist, target.z)
  -> MathLibrary.find_look_at_rotation(loc, target)

SceneCapture2D
  texture_target   = 512x512 RTF_RGBA8            # NOT sRGB
  capture_source   = SCS_FINAL_COLOR_LDR
  capture_every_frame = False
  -> capture_scene() -> RenderingLibrary.export_render_target(world, rt, dir, label+".png")
```

Set the camera transform on the actor's **root component**
(`cam.get_editor_property("root_component")` -> `relative_location`/`relative_rotation`);
setting it on the actor directly is rejected for not transacting.

## Adding an exhibit to a row

Observed grid: rows at Y = 0, -1350, -2700; X steps of 330 (Worker 0, Minion 330,
Elite 660, Boss 990, Hero 1320).

- SkeletalMeshActor, yaw 0, ground Z 0
- tags: `GalleryExhibit` + `GalleryIndex_<N>`  (the capture enumerates on both)
- animation mode `ANIMATION_SINGLE_NODE`, playing the rig's own idle
  (`comp.get_editor_property("animation_data").set_editor_property("anim_to_play", seq)`
  then `comp.play(True)` - the `playing` property does not exist on SingleAnimationPlayData)
- scale so the creature's world height matches its tier neighbours (Mutants_Hero / Paragon
  Rampage sits at 1.076 to match Mutants_Boss at 238 cm)
- plaque `TextRenderActor` named `<Actor>_Label` at X+6, Y+118, yaw 90
- save the level (`LevelEditorSubsystem.save_current_level()`)

## UE 5.8.4 API traps hit while doing this

- `SkeletalMeshComponent` has no `get_bone_names`; `mesh.get_bounds()` exists but
  `get_editor_property('bounds')` does not. `comp.get_all_socket_names()` returns the bone
  names as well as sockets.
- `SkeletalMesh` has no `get_num_materials`; material slots are
  `mesh.get_editor_property("materials")` (FSkeletalMaterial entries).
- `comp.get_editor_property("skeletal_mesh")` is deprecated - use `get_skinned_asset()`.
- `color_gain` / `color_saturation` are `Vector4`, not `LinearColor`.
- `get_component_by_class(unreal.PostProcessComponent)` returns None on a PostProcessVolume;
  read `volume.get_editor_property("settings")` instead.
- **PIE block:** while PIE runs, `UnrealEditorSubsystem.get_editor_world()` returns None and
  the level has 0 actors, so the script silently finds no exhibits. Close it with
  `LevelEditorSubsystem.editor_request_end_play()`; the world is back on the NEXT call.
- Mutations need `actor.modify()` first (or `ScopedEditorTransaction`), or the lint rejects
  `set_actor_scale3d` / `set_actor_location` as non-transacting.
- `HitResult` in Python exposes neither `b_blocking_hit` nor `blocking_hit`, so the
  line-trace that was meant to shorten the camera distance still logs "trace skipped" and
  falls back to the 150 cm cap. Fix the attribute name before relying on it.

## Verifying the set

Exports are asynchronous - files written inside the same script are not readable yet, so
check afterwards in a second call: count the files and hash them; all 30 should be distinct
md5. Identical hashes mean captures were not actually re-rendered.

## Reuse for invaders and store items

- Invaders live under `/Game/Invaders/<Pack>/` and follow the same actor pattern
  (`<Family>_<Tier>` label, `GalleryExhibit` tag, plaque `+118 Y`). Same script, same
  parameters; only the light scale and the head ratio may need a pass per family.
- Store items are props, not rigs: no head bone, so frame the mesh bounds (above) and drop
  the light dimming only if the prop is self-lit (emissive surfaces are unaffected by
  `LightComponent` intensity and stayed bright at 10%).
- Keep the rule that saved a lot of time here: **one shot, then review** - never launch a
  full batch on unverified framing.
