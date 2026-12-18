---
name: gallery-slot
description: >-
  Add a character to a Dungeon Core dev gallery (L_DenizensGallery,
  L_InvaderGallery, L_MonsterTierGallery, L_ItemsGallery) over Unreal MCP:
  export from Blender, import the mesh and clip, place the actor, tag it so
  it can be selected, label it and light it. Use for "put X in the gallery",
  "add X to the denizens gallery", a new character that needs a slot, or a
  gallery character that cannot be clicked, shows no ring, or stands in the
  dark.
---

# Add a character to a dev gallery

`gallery-is-canon.mdc` still applies: until the slot points at it, it is not
a character. This is the whole slot, not just the actor.

**Character Creator FBX** (dwarfs/denizens from `D:\DungeonCore`): import + idle
via [cc-ue-character-import](../cc-ue-character-import/SKILL.md) first — do not
Blender-author or Blender-fix CC animations. This skill is tags / layout / lights.

## The one that wastes an evening: the two tags

`BP_GalleryPawn` finds candidates with
`GetAllActorsWithTag("GalleryExhibit")` — **an actor without that tag cannot
be selected at all**, no matter what its collision says. `UpdateGalleryRing`
then looks the actor up by a second tag, `GalleryIndex_0` … `GalleryIndex_29`,
and without it hides the ring and logs
`GALLERY_RING ERROR missing canonical GalleryIndex_0..29`.

So every exhibit needs **both**:

```
GalleryExhibit
GalleryIndex_<next free integer>
```

Read the existing exhibits' tags first and take the next free index — they are
not in row order (in L_DenizensGallery: Bandit1=0, Bandit2=1, Bandit_Scout=2,
Golem=3, Ghost=4, Traveler=5, Starving Beast=6).

Collision and physics assets are **irrelevant** to gallery selection. None of
these characters has a physics asset. Don't go looking there.

## Slot layout (L_DenizensGallery, re-read live 16 Dec 2026)

| Thing | Value |
| --- | --- |
| Row | along X at **330 cm** spacing, Y 0, yaw 0, scale 1 |
| Taken | 660 Rat_Swarm (8), 990 Bandit_Scout (2), 1320 Bandit2 (1), 1650 Bandit1 (0), 1980 Bat_Flock (7), 2310 Ghost (4), 2640 Golem (3), 2970 Traveler (5), 3300 Starving_Beast (6) |
| **Row is FULL** | The cave's east wall spans X **3376–3776**, so nothing fits past 3300 — a slot at 3630 would sit inside the wall. The west wall ends at X 287, and 660 took the last gap there. **The next denizen needs a second row or a moved wall, not another slot.** |
| Label | `TextRenderActor` at **(X, 118, 1)**, yaw 90, WorldSize 20, white, `EHTA_Center` / `EVRTA_TextBottom`, actor label `<Name>_Label` |
| Light | one `SpotLight` per slot at **(X, 0, 320)**, pitch −75, **9000** Candelas, AttenuationRadius 900, cone 12 / 34, CastShadows **false** |
| Playback | `AnimationMode = AnimationSingleNode`, `AnimationData.animToPlay = <clip>`, `bSavedLooping` and `bSavedPlaying` true |

Check the lights before assuming they're global — slots get missed. Traveler
had no spotlight for who knows how long.

## Export out of Blender

- **Select the armature and the character mesh only.** A donor rig's mesh left
  in the scene exports as a second section and lands in Unreal as one
  skeletal mesh with two material slots. Tell: vertex count well above the
  mesh's own, `get_section_count` returns 2.
- `add_leaf_bones=False`, `bake_anim=True`, `bake_anim_use_all_actions=False`,
  `mesh_smooth_type='FACE'`, `apply_scale_options='FBX_SCALE_NONE'`.
- The exporter needs a real view context over MCP, or it raises
  `'Context' object has no attribute 'selected_objects'`:

  ```python
  with bpy.context.temp_override(window=win, area=area, region=region,
                                 selected_objects=[arm, mesh],
                                 active_object=arm, object=arm):
      bpy.ops.export_scene.fbx(...)
  ```

### Animation length must be frame-aligned, or it is silently dropped

Unreal resamples at 60 fps and **refuses any clip whose length is not a whole
number of 60 fps frames**. The import still reports success and still creates
the mesh; only the log says why there is no AnimSequence:

> Animation length 3.958 is not compatible with import frame-rate 60 fps
> (sub frame 0.5), animation has to be frame-border aligned.

96 frames at 24 fps = 3.958 s = 237.5 frames at 60. Dropped.
**Author at 30 fps** and any frame count aligns (`(N−1)/30 × 60 = 2(N−1)`).
121 frames at 30 fps = 4.000 s = 240. Good.

Read the log after any import that should have produced a clip:
`LogsToolset.GetLogEntries` with pattern `(?i)(animation length|frame-rate)`.

## Import

`SkeletalMeshTools.import_file`, `skeleton` = the character's existing
Skeleton for an animation-only pass. It **always also creates a SkeletalMesh**
next to the clip — delete that, then `AssetTools.move` the clip from
`<Name>_Anim` to `<Name>`.

Folder convention under `/Game/Denizen/<Character>/`: clips in `Motion/`.
Note the content root is **`/Game/Denizen/`, singular**, whatever
`Design/Denizens.md` says about `/Game/Denizens/<Role>/<Name>`.

Verify after import: `get_section_count` == 1, one material slot, vertex
count in line with the source, and `get_bounds` matching the Blender
dimensions 1:1 (no scaling should be needed).

## MCP scripting notes

- A tool error inside `execute_tool_script` **aborts the whole script even
  inside try/except**. Never probe speculative property names in a batch —
  read `list_properties` first, or query one property per call.
- Filter components by the **leaf name**, not the refPath:
  `TextRenderActor_6.Sprite` contains "TextRender" and will match.
- `CaptureViewport` returns a multi-MB base64 PNG that blows the token limit.
  Let it persist to a file, then extract and downscale it outside the editor.
