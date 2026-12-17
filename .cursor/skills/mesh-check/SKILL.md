---
name: mesh-check
description: >-
  Inspect a freshly imported Hi3D / img2model mesh in Blender before any
  rigging: shell count, boundary edges, degenerate faces and edges, winding,
  shading, UVs, material and texture state, shape keys, scale and origin —
  then run the standard fix pass ending in collapse decimate to ~30k tris
  (hard max under 100k). Read-only until the user approves the fix. Also
  covers fitting a donor skeleton to the cleaned mesh and binding it, plus
  the Blender-over-MCP scripting traps that waste hours. Use for "run the
  mesh skill", "check the mesh", "check this model", shells, loose parts,
  non-manifold, new Hi3D import, new denizen/monster/prop arriving in
  Blender, fitting a borrowed rig, automatic weights.
---

# Mesh check (Dungeon Core)

Run this on **every** new Hi3D / img2model mesh, before AccuRIG, before
decimation, before anything in Unreal. Two stages, and **stage 2 waits for the
user's word**.

Related: `pipeline/character-import-recipe.md` (project docs) for poly budgets,
shape keys and verify-after-import; `notes_future/measuring-character-height.md`
for scale.

---

## Stage 1 — check (read-only, never edits)

Run `scripts/check.py` (below) against the object name. It prints five blocks:
TRANSFORM, TOPOLOGY, WELD PREVIEW, MATERIALS / TEXTURES, RIG / KEYS.

### What normal Hi3D output looks like

These are **not** defects. Every model arrives this way:

| Finding | Typical | Meaning |
| --- | --- | --- |
| Shells | 10–300 | Hi3D fragmentation, not anatomy. Welds to 1. |
| Boundary edges | thousands | Same cause. |
| All faces flat-shaded | always | Needs shade smooth. |
| All triangles, no quads | always | Fine. |
| Base Color only | always | No normal/roughness; Metallic 0, Roughness 0.5. |
| Texture packed, `filepath` empty | always | Must be unpacked before Unreal. |
| Zero-area faces / zero-length edges | tens to thousands | Dissolve them. |
| Parented to the `world` empty | always | Harmless. |

### What is an actual problem

- **Non-manifold edges (>2 faces) above 0** — rare; fix before rigging.
- **Inconsistent winding above 0** — flipped normals; recalculate outside.
  **Only on a closed mesh.** `recalc_face_normals` orients by enclosed volume,
  so on an open sheet — a wing membrane, a cape, any single-layer surface — it
  has nothing to work from and its answer is arbitrary. For those, use the
  **Face Orientation** overlay with a closed mesh in frame as the control: back
  faces read red, and the closed mesh's outward normals give a known-good blue
  to compare against. Cost on the bat, 16 Dec 2026: all 374 wing faces
  "disagreed" with recalc while the closed body returned 0, that contrast was
  read as a flipped wing, and the wing had been correct all along.
- **UVs outside 0–1, or no UV layer** — texture will not land.
- **Shape keys present with real displacement** — Blender refuses to apply any
  modifier to a mesh with shape keys, so decimation is blocked. On these
  characters the 92 CC slots are empty (max displacement well under 0.001 mm);
  verify every key in full before clearing, never sample every Nth vertex —
  facial morphs touch only the face and a coarse sample misses them.
- **Scale** — Hi3D sizes are arbitrary. Compare the cm dimensions against the
  intended tier before rigging. Scaling after AccuRIG means redoing it.

### Picking the weld threshold

The script previews 0.5 / 1 / 2 / 5 mm. Rule: **stay well under the median edge
length** and take the smallest value that reaches 1 shell. 0.5 mm against a
~2 mm median is the usual answer. Larger values keep welding real geometry away
— at 5 mm it is decimating, not repairing.

Characters that are already rigged are the exception: a heavy weld there
(0.15 on the elf, 291 shells -> 14) preserves weights and UVs but can fuse
props into the body, which is why props must come off first.

### Do not trust a checker-texture UV test

Swapping a grid checker into Base Color to inspect UVs gives **false positives**
under texture-streaming pressure: a freshly assigned texture never streams past
its lowest mip, and a 4x4 mip over a body looks exactly like collapsed UVs.
Check instead that the model's own resident diffuse puts fine detail on the
right geometry.

---

## Stage 2 — fix pass (only after the user approves)

1. **Back up first** — `bpy.ops.wm.save_as_mainfile(filepath=r"E:\Dungeon Core\rig_backups\<Name>_precheck.blend", copy=True)`.
2. Object mode, the target the only selected and active object.
3. Edit mode, select all:
   - `bpy.ops.mesh.remove_doubles(threshold=<chosen>)`
   - `bpy.ops.mesh.dissolve_degenerate(threshold=0.0001)`
   - `bpy.ops.mesh.delete_loose()`
4. Object mode, `bpy.ops.object.shade_smooth()`.
5. **Unpack the texture** to `imports/textures/T_<Name>_D-v1.png`: set
   `filepath_raw` + `file_format`, call `image.save()`, then clear the pack
   with the operator below. `image.unpack(method='REMOVE')` does **not** work
   on this build (`REMOVE` is not in the enum), `image.packed_file = None` is
   read-only, and `unpack_item` wants `id_type` as an **int**, not `'IMAGE'`:

   ```python
   IM = ord('I') | (ord('M') << 8)   # 19785, Blender's ID code for Image
   bpy.ops.file.unpack_item(id_name=img.name, id_type=IM, method='USE_ORIGINAL')
   ```

   Verify `bool(img.packed_file) is False` afterwards — a silent failure here
   leaves the 4K map living inside the .blend and Unreal never sees it.
6. **Origin to the feet**: 3D cursor to bbox centre X/Y at min Z, then
   `bpy.ops.object.origin_set(type='ORIGIN_CURSOR')`. Do this *after* the weld,
   since the bbox moves.
7. **Re-check non-manifold after the weld — it can create them.** On the
   Starving Beast a clean mesh (0 non-manifold) came out of a 0.5 mm weld with
   **16** >2-face edges, where the weld fused two surfaces onto a shared edge.
   Repair locally, never globally:

   ```python
   bpy.ops.mesh.select_non_manifold(extend=False, use_wire=True, use_boundary=True,
                                    use_multi_face=True, use_non_contiguous=False, use_verts=True)
   bpy.ops.mesh.select_more()
   bpy.ops.mesh.remove_doubles(threshold=0.001)
   # reselect, then:
   bpy.ops.mesh.fill_holes(sides=4)
   ```

   That took it 16 -> 6 non-manifold and 8 -> 3 boundary for 30 verts. A
   handful of survivors out of ~168k verts is not worth chasing with a bigger
   threshold; note the count and move on, but do check whether AccuRIG
   complains before deciding it is harmless.
8. **Decimate (last geometry step).** Collapse decimate so triangle count is
   **under 100 000**, targeting **~30 000**.

   ```python
   target = 30000
   # tris = current triangle count from bmesh
   mod = o.modifiers.new(name='Decimate', type='DECIMATE')
   mod.decimate_type = 'COLLAPSE'
   mod.ratio = target / tris
   mod.use_collapse_triangulate = True
   bpy.ops.object.modifier_apply(modifier='Decimate')
   ```

   Hard floor: if still ≥100 k, run a second pass to ~30 k. Separate wings and
   props *before* decimating — collapse welds thin membranes together.

   Role overrides (only when the user says so): a Denizen that spawns in groups
   can go lower (bat ships at 9 352). Do not invent a higher budget without
   asking.

9. Re-run stage 1 and confirm: 1 shell, 0 degenerates, 0 flat faces, texture
   has a filepath and is no longer packed, **tris under 100 k (≈30 k target)**.

### Always leave alone unless asked

Rotation, scale, and the `world` parent. Squaring yaw and rescaling are
separate, deliberate steps with their own measurements.

---

## Notes

- `execute_blender_code` keeps state between calls; `bpy.app.driver_namespace`
  survives if a value is needed later.
- A `bpy.ops.mesh.select_all` on an aborted call can leave the mesh in Edit
  Mode. Always force OBJECT mode at the top of a script.
- Blender's UI here shows Imperial units while Python values are metres.
- PIE blocks asset edits in Unreal and fails silently; irrelevant in Blender
  but relevant the moment this hands off.


---

# Scripting Blender over MCP — traps that cost real time

Learned the hard way on the Starving Beast, 15 Dec 2026. Every one of these
produced a result that *looked* plausible and was wrong.

## 1. Direct property assignments get reverted by later operators

`arm.scale = (...)` and friends are silently rolled back when a subsequent
`bpy.ops.*` call runs — `mode_set`, `render.render` and `frame_set` all did it.
The bone edits made inside the same script survived, so the rig ended up
fitted to a scale the object no longer had: a bind that verified clean and
then drew at exactly 1.98x.

- **Re-assert the value after every operator**, immediately before any
  measurement or render.
- **Never read `matrix_world` once at the top of a long script.** Either
  re-read it after `bpy.context.view_layer.update()`, or build the matrix from
  known numbers: `world = SCALE * local + TRANSLATION`.
- `bpy.ops.ed.undo_push()` held it across one operator but not across later
  ones. Don't rely on it.
- **Saving the file persists the correct value.** When a session has gone
  sideways, save, reopen, and verify, rather than patching the live state.
- Tell-tale: everything is out by a clean ratio (2x, or 1/0.5043).

## 2. Writing bone head/tail one bone at a time double-applies at joints

Setting a connected child's `head` drags its parent's `tail` to match. Process
bones in a loop reading current values and every shared joint gets the offset
twice — the paws landed at exactly 2x the intended offset.

**Snapshot every bone's head and tail first, compute all new positions from
the snapshot, then write.** Writing identical values to a shared joint is
harmless; reading an already-moved one is not.

## 3. Appending an object brings only its *assigned* action

`bpy.data.libraries.load(..., dst.objects=[...])` pulls the action in
`animation_data`, nothing else. The wolf's walk cycle had to be appended
separately with `dst.actions`. Repeated re-appends also pile up orphans
(`Wolf_Howl.001` … `.005`) — purge with `users == 0` before re-appending.

## 4. Blender 5.x killed `action.fcurves`

Slotted actions now nest: `act.layers[].strips[].channelbags[].fcurves`.

## 5. The action may animate the ARMATURE OBJECT, not just its bones

**Check this first whenever an object transform you set refuses to stick.**
The Sketchfab wolf's action carried nine object-level curves — `location`,
`rotation_euler`, `scale` — keyed to the import scale of 0.012, sitting
alongside the pose-bone channels. Every frame change, render and save drove
the armature's scale straight back, so a correct fit silently became 1.98x
and a verified bind redrew at double size. It cost three wrong passes and
looks exactly like an undo bug, which is the wrong thing to chase.

Object channels have a bare `data_path` (`"scale"`); bone channels read
`pose.bones["X"].scale`. Strip the bare ones:

```python
OBJ = {"location","rotation_euler","rotation_quaternion","scale",
       "delta_location","delta_scale"}
for act in bpy.data.actions:
    for lay in act.layers:
        for st in lay.strips:
            for cb in st.channelbags:
                for fc in [f for f in cb.fcurves if f.data_path in OBJ]:
                    cb.fcurves.remove(fc)
```

**The donor file still has them.** `Wolf_v1.blend`'s howl action was never
cleaned, so appending from it again reintroduces the problem. Strip on every
append, and verify by setting the scale, stepping a few frames, and reading
it back.

## 6. FBX animation bakes location on every bone

This 122-bone rig had **306 location curves across 102 bones**. Pose location
is in armature units, so **if you rescale the rig, the location keys must be
scaled by the same factor** or the animation explodes. Rotations are safe.

This is also why a donor animation only fits the rest pose it was authored
against: change the rest pose and baked translations land in the wrong place.

---

# Fitting a donor skeleton to a cleaned mesh

Measure the target from its own geometry; never eyeball it.

- **Paws**: vertices below 8 cm, split by sign of X then front/back by the
  midpoint of their Y range. Four cluster centroids = four paw targets.
- **Shoulder and hip**: widest cross-section in the front and rear halves.
  The haunch's widest point is *not* the femur head — treat any hip delta
  derived this way as soft.
- **Ears**: do **not** take the global Z maximum of the head region. On a
  maned creature that is the hackle ridge. Slice along Y and look for where
  the *lateral* (|X| > 2.5 cm) maximum jumps outward — on this beast, ears at
  18–22 cm back from the nose at X ±9.7, against a ridge sitting at X ±2.7.
- **Scale**: compute by height, by overall length, and by shoulder-to-hip
  span. They will disagree (0.5043 / 0.5128 / 0.6298 here). Height is the
  safest base because it drives leg length; the rest is per-bone fitting.
- **Legs**: offset each chain in X on a ramp — zero at the top joint, full at
  the paw — so the stance widens without dislocating the shoulder.
- **Head**: rotate the whole head group onto the target's head axis, **no
  scaling**. The donor's `Nose` bone sits inside the muzzle, so matching it to
  the target's snout tip inflated the skull 40% and pushed the ears outside
  the mesh.
- **Tail**: rotate *and* scale — base and tip are both honest landmarks.

## Validate before binding: every bone inside the mesh

For each bone head, take the target's vertices within 2 cm in Y and check the
head falls inside that slice's X and Z range. Expect **one** failure: `Root`,
which belongs on the floor. Anything else is misplaced.

## Binding with automatic weights

1. `use_deform = False` on every `_end` stub (63 of them here) and on `Root`,
   which sits outside the mesh and is a classic heat-weighting failure. 122
   bones became 58 — a sane game skeleton, and it bound in 4.3 s.
2. `bpy.ops.object.parent_set(type='ARMATURE_AUTO')` with the mesh selected
   and the armature active.
3. Check **zero vertices with zero total weight**. Groups with no influence
   are fine where the mesh lacks that feature (the eye bones found nothing
   here, since there is no separate eyeball geometry).
4. **Ground it across the whole cycle, not at one frame.** Sample the
   deformed mesh's lowest vertex at every frame. A donor gait on a body with
   different leg proportions will not plant flat: this cycle varied by
   3.2 cm, so no single offset fixes it. Lifting by the deepest sink leaves
   the creature hovering with no foot down; lift by `-(min+max)/2` instead to
   split the error (here 1.54 cm, giving 1.6 cm of clip and 1.6 cm of float
   against 3.2 cm of clip). A real fix means footplant IK or a purpose-made
   clip.
5. **Test by posing, not by looking at the rest pose.** Step through the cycle
   and watch the deformed bounding box: steady dimensions and a clean return
   to frame 1 mean it is sound. A size that balloons at frame 1 means the
   transform problem in trap 1, not bad weights.
