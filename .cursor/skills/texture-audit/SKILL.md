---
name: texture-audit
description: >-
  Audit Dungeon Core characters and props for missing PBR maps, then fix them.
  Sweeps /Game/Monsters, /Game/Invaders and /Game/Props via Unreal MCP, reports
  which assets are missing Diffuse/Normal/Roughness, imports and wires maps that
  already exist on disk, and hands genuinely-absent maps to ai-texture-generator
  only after the user approves. Use for missing textures, missing normal map,
  untextured character, grey or chalky mesh, "check the textures on X",
  material only has a diffuse, texture gap report.
---

# Texture audit (Dungeon Core)

Finds characters and props whose materials are missing maps, and closes the gap
with maps that already exist before generating anything new.

**Not this skill:** a new tiling material from scratch → [ai-texture-generator](../ai-texture-generator/SKILL.md). Skin tint/wet-dry/mottle on a material that already has its maps → the CC skin-family recolor flow. HUD icons → [store-icon-pipeline](../store-icon-pipeline/SKILL.md). Finding a library pack that already fits → [asset-library-lookup](../asset-library-lookup/SKILL.md).

**Generation is the last resort, not the first move.** Most "missing" maps on this project are not missing — they are sitting in the character's own `textures/` folder and never reached Unreal. Generating a duplicate wastes fal credits and gives a worse result than the Firefly/Hi3D map that already exists.

## Required set

| Map | Status | Notes |
| --- | --- | --- |
| `_D` diffuse / base colour | **required** | |
| `_N` normal | **required** | |
| `_R` roughness | **required** | CC ships *smoothness* — see step 4 |
| `_AO`, `_M`, `_H` | optional | List as "also available" or "also absent". **Never** a gap on its own, and never a reason to generate |

Metallic on an unarmoured organic creature and height on anything without displacement are deliberate omissions, not holes.

## Phase A — sweep (changes nothing)

Run the whole sweep before touching one asset. Output is a report; the user picks from it.

1. **Probe Unreal MCP.** Down or erroring → report in the first paragraph and stop, per [mcp-down-stop.mdc](../../rules/mcp-down-stop.mdc). No disk-only fallback audit.
2. **PIE running → stop it** with `EditorToolset.EditorAppToolset.StopPIE`. Don't ask, per [pie-close-freely.mdc](../../rules/pie-close-freely.mdc).
3. **Collect the assets.** `AssetTools.find_assets` per bucket from [content-folder-layout.mdc](../../rules/content-folder-layout.mdc) — `/Game/Monsters`, `/Game/Invaders`, `/Game/Props` — filtered to `SkeletalMesh` and `StaticMesh`.
   **Do not `list_folders` recursively.** `/Game/Invaders` alone holds 2,114 subfolders and the result blows the token cap.
4. **Per mesh, read the real maps.** `ObjectTools.get_properties(instance, ["Materials"])`
   for a SkeletalMesh, `["StaticMaterials"]` for a StaticMesh, gives the material per
   slot. **Then branch on what that material is — this is where the audit goes wrong.**

   **MaterialInstanceConstant → read `TextureParameterValues` on the instance itself.**
   Never resolve it to its parent and audit that. A CC character is an instance of one
   shared Reallusion master whose graph holds only placeholder samples named `Black`,
   `White`, `Gray` and `Normal_Default`. Auditing the parent audits the template, so
   every CC character in the project returns the same answer and all of it is fiction.
   The real maps are parameters: `Base Color Map`, `Normal Map`, `ORM Map`,
   `Metallic Map`, `Glow Map`. A parameter absent from the list is a genuine gap.

   **Plain Material → `MaterialTools.get_property_input` per output**, and check *what*
   drives it, not merely that something does. The expression refPath carries the node
   class: `…:MaterialExpressionTextureSample_0` is a real map; `Constant`,
   `LinearInterpolate` or `MaterialFunctionCall` is not. A Constant on Roughness is the
   normal output of an FBX import and passes a mere connected/not-connected test.

   Either way, counting texture assets in the content browser is the wrong test — an
   imported-but-unwired map looks identical to a present one and renders like an absent one.

   **ORM carries roughness.** Where an `ORM Map` is set, roughness is present in its
   green channel and must not be reported missing. On CC characters the usual real gap
   is the **normal map**, with base colour and ORM already in place.
5. **Find the source maps on disk** for every gap, in this order:
   - the character's own folder: `imports/hi3d/<Family>/<Name>/textures/` (Hi3D/Firefly names `_ao`, `_metallic`, `_smoothness`, `_height`, `_normal`, `_edge`, `_diffuseOriginal`)
   - the `.fbm` beside the FBX — **two files in it means the CC export dropped the rest**, which is the usual cause; see §3 of `pipeline/character-import-recipe.md`
   - `imports/textures/` for anything already generated
   - a library pack that fits, via [asset-library-lookup](../asset-library-lookup/SKILL.md)
6. **Classify and report.** Write `tmp/texture-audit-YYYY-MM-DD.md` and give a link plus backtick path per [markdown-local-links.mdc](../../rules/markdown-local-links.mdc).

| Class | Meaning | Next step |
| --- | --- | --- |
| **Complete** | D, N, R all wired | nothing |
| **Unwired** | map asset is in `/Game` but drives no output | phase B, wiring only |
| **Fixable** | map exists on disk, not in `/Game` | phase B, import + wire |
| **Needs generation** | nothing on disk, in a pack, or in `imports/textures/` | phase C, **user approval first** |

Then **stop** and let the user pick. A whole-project sweep that silently starts editing fifty materials is not an audit.

## Phase B — import and wire (automatic once the user picks)

For each asset the user names, no further confirmation needed.

1. **Import** with `TextureTools.import_file` into `/Game/<Bucket>/<Name>/Textures`, named `T_<Name>_D` / `_N` / `_R` / `_M` / `_AO` / `_H`.
2. **Settings:** `_N` → `TC_Normalmap`; every other map → `TC_Masks`; `SRGB` false on all but `_D`.
   `ObjectTools.set_properties` takes `instance` and `values`, where **`values` is a JSON string**. Object paths use the `Package.Object` form (`/Game/…/T_Foo_N.T_Foo_N`).
3. **Measure every map before wiring it.** Mean and range per channel, with `cv2`:
   - a metallic map at a flat high value turns the whole character to chrome — a correctly masked one has a full 0–1 range (the Toad Paladin's averaged 0.36)
   - a valid tangent-space normal reads R/G ≈ 128, B ≈ 250+; anything else is a blue picture, not a normal map
   - AO should sit high (0.85+) and only dip in crevices
   A map that fails this is a gap, not an asset. Say so rather than wiring it.
4. **Roughness: invert the smoothness map offline.** CC ships smoothness, never roughness. `cv2.bitwise_not`, saved to `imports/textures/T_<Name>_R.png`, then imported — not a OneMinus node in the graph, so the asset is a real roughness map that any material can reuse.
5. **Wire:** one `MaterialExpressionTextureSample` per map, set `Texture` and `SamplerType: SAMPLERTYPE_Masks` (`SAMPLERTYPE_Normal` for `_N`), then `MaterialTools.connect_to_output` the **`R`** output to `MP_Roughness` / `MP_Metallic` / `MP_AmbientOcclusion`.
6. `layout_expressions` → `recompile` → `AssetTools.save_assets` with an **explicit list**. Never `save_assets([])`; save-all blocks the game thread for minutes.
7. **Look at it.** `EditorAppToolset.CaptureAssetImage` on the mesh, decode the base64 PNG and open it. It is the cheapest check that the material compiled and the character has not gone black or chrome. Too small to judge blotch scale — for that, the gallery.

### Leave alone unless asked

- **A working diffuse.** If base colour is already wired and renders, don't swap it for a same-named PNG on disk on a hunch about the filename.
- **`_H`.** Import it, leave it unwired — displacement changes the silhouette and that is a design decision.
- **`_edge`.** A Hi3D cavity map with no standard material output.

### Store items carry one extra check

Props under `/Game/Props/StoreItems` need an **emission layer** so they can take the theme colour. A store item with complete PBR maps and no emission input is still incomplete — flag it, and route the crystal/emission split to the dungeon-core-crystal-slots flow rather than wiring it here.

## Phase C — generation (approval gate)

Only for **Needs generation**, and only after the user says so in a new message.

1. List what will be generated and what it will cost before asking. One material per run.
2. Hand to [ai-texture-generator](../ai-texture-generator/SKILL.md) and follow that skill, including its own approval gate. Do not inline its curl call here.
3. A character skin is a UV atlas, not a tiling surface — a generated seamless texture fits a detail or mottle overlay, not a replacement diffuse. If what is missing is the atlas itself, the answer is a re-export from CC or a new Hi3D pass, not fal.

## Pitfalls

- **Counting texture assets instead of reading the material.** The failure that makes this skill necessary.
- **Resolving a MaterialInstance to its parent and auditing the parent.** Audits a shared
  template, not the character. Worst failure this skill has made — it reported a whole
  roster as complete on 13 Dec 2026.
- **Treating "an expression is connected" as "a texture is present."** Check the node class.
- **Reporting roughness missing when an ORM map is set.**
- **Generating before checking disk.** The maps are usually already there, one folder away.
- **Treating a missing AO or metallic as a gap.** Only D/N/R are required.
- **Wiring a flat-white metallic.** Measure first.
- **Adding a OneMinus instead of inverting smoothness.** The next material has to repeat the node.
- **`list_folders` recursive on a family folder.** Thousands of entries; use `find_assets`.
- **Letting the sweep run long.** 5-minute hard cap per [long-running-process-cap.mdc](../../rules/long-running-process-cap.mdc) — narrow to one bucket and report rather than grinding.
- **Reporting an asset as fixed without rendering it.**

## References

- Import procedure and the CC two-map export trap: `pipeline/character-import-recipe.md` §3
- Unreal MCP tool gaps: same doc, §9
- Known-good example: Toad Paladin, 13 Dec 2026 — five maps imported, R/M/AO wired into `pbr_material`
