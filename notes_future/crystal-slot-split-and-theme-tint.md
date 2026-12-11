# Splitting a one-material prop into body + crystal slots, and tinting it by theme

First done: 10 Dec 2026, on `Decoy_Core`. Written up because several other store
items need the same treatment.

## Why

Hi3D/GLB props arrive as a single mesh with a single material slot called
`pbr_material`. If the crystal and the stone base share that one slot, there is
no way to give the crystal its own material in Unreal. Blender is only needed to
*split the slot* — it cannot carry a crystal **look** into Unreal (see
"What does not transfer").

## Candidates

Every item under `/Game/Props/StoreItems/Staging/` imports with exactly one
`Materials/pbr_material`. The ones that glow, per `Design/Store.md`, are the ones
that need a second slot:

Ley Conduit · Mana Reservoir · Siphon Font · Mirror Pillar · Scrying Lens ·
Decoy Core (done)

Likely also: Crystal Barricade, Prism Beam Trap, Shard Sentinel.

## Method

### 1. Find the source file — do not export from Unreal

The `.uasset` records its import path. No Unreal export is needed:

    strings -n 6 <Item>.uasset | grep -iE '\.(fbx|obj|glb|gltf)'

For Decoy_Core this gave `E:/Dungeon Core/imports/items/Decoy Core.glb`.

### 2. Decide how to separate the two parts

Check connected components first. If the crystal is a separate geometric island,
split by connectivity — clean and exact.

`Decoy Core.glb` was **one welded component**, so connectivity was useless. What
worked instead: **texture luminance**. The base is dark stone, the crystal is
bright. Sample the texture at each triangle's UV and threshold.

Measured on Decoy_Core — a clean bimodal split:

| Region | Mean luminance |
| --- | --- |
| Base  | ~25 |
| Crystal | ~170 |

Threshold at 120. Boundary landed at Y ≈ -0.20 (glTF is **Y-up**).

### 3. Clean the boundary

Raw thresholding leaves strays where the texture has dark smudges on the crystal.
Two passes fix it:

1. **Neighbour majority vote** over shared-edge triangle adjacency, ~12 iterations.
2. **Island fold** — compute connected components within each label and flip every
   island under ~5000 triangles to the opposite label. Do this as a **single pass**.
   Iterating "keep only the largest island" oscillates: it flipped 736 triangles
   back and forth forever.

Decoy_Core final: base 111,142 tris / crystal 91,356 tris, 77 small islands folded.

### 4. Verify before touching Unreal

Render an orthographic front/side preview with the two groups in contrasting
colours and actually look at it. The first attempt had visible speckles in the
crystal that the numbers alone did not reveal.

### 5. Write the split file

Two primitives sharing the same attribute accessors, different index accessors,
two materials (`pbr_material`, `crystal`). **Back up the original first** —
`<name>_ORIGINAL_1slot.glb`.

Sanity-check by importing into Blender and reading `material_slots` and
`polys_per_slot`. Confirms the hand-written glTF is valid before it reaches Unreal.

### 6. Get it into Unreal

**Right-click the asset → Reimport.** This is the only good route:

- `StaticMeshTools.import_file` rejects `.glb` — FbxFactory takes `fbx`/`obj` only.
- `import_file` also **refuses to overwrite an existing asset**, so it cannot
  replace the mesh in place.
- Deleting and re-importing would break every Blueprint reference.

Reimport uses the original glTF factory, keeps slot 0's material assignment, and
preserves all references. Converting to OBJ is a dead end for the same
overwrite reason — don't bother.

Stop any running PIE session first (`EditorAppToolset.StopPIE`).

## What does not transfer

A Blender **procedural** material (noise → colour ramp → bump, no image textures)
carries nothing through glTF or FBX. Export gives Unreal a flat base colour and
nothing else.

Baking it is only partly worth it. Measured on the asset-library
"Procedural Crystal":

| Map | Result |
| --- | --- |
| BaseColor | **Flat constant** (44, 83, 42), std ~2.5 — that is edge bleed only. Useless. |
| Roughness | std 27.9, range 3–154. **Worth keeping.** |
| Normal | Subtle facet detail, range 106–149. **Worth keeping.** |

So: bake Roughness and Normal, skip BaseColor, and **always check the standard
deviation** before assuming a baked map carries anything.

Useful numbers off that material's Principled BSDF: Transmission 0.91, IOR 1.45,
Metallic 0. Those go into the Unreal translucent material by hand.

Bake notes: duplicate the object, delete all faces whose `material_index` is not
the crystal's, and give the duplicate a **copy** of the material so the
asset-library original is untouched. Cycles, GPU, 1 sample is enough for
colour/roughness/normal passes. Margin 12.

## Theme tinting — follow the design docs, not the Blender look

From `Design/General.md`:

- The crystal **body is always frosted white quartz**, low emission.
- The theme colour tints **only** the fracture glow, pulse and point light —
  "the body stays a neutral canvas."
- Master material params on the real core: `CoreColor`, `PulseIntensity`,
  `FractureGlow`, `StateOverride`.

**Reserved colours, never in the palette:** teal, emerald, white-hot, red,
violet/amethyst.

The asset-library green (44, 83, 42) **is emerald** — it is on that list and
cannot ship. This is the trap: whatever looks good in Blender is probably a
reserved colour.

From `Design/Store.md`: the glowing store items **follow the theme tint**, and the
Decoy Core must not be mistaken for the real core's `CoreColor`. So the decoy
glows the theme colour while the real core glows the player's chosen `CoreColor`
— that is what keeps them readable apart.

Material shape:

- Translucent, IOR 1.45
- Base Color: neutral frosted white quartz constant
- Roughness / Normal: the baked maps (colour-neutral, so they tint freely)
- Emissive: `ThemeTint` (vector param) x `GlowIntensity` (scalar), one material
  instance per theme

Exact per-theme glow colours are still an open question in `Design/Store.md`.
CC imports also arrive with `Self Illumination` at 5, which usually needs
turning down.

## Nanite vs translucency — the one that cost the most time

**These props import with Nanite enabled, and Nanite does not support translucent
materials.** A translucent material on the crystal slot renders inconsistently and
can disappear entirely. On Decoy_Core it looked washed out and flat for several
passes, then vanished completely after an editor restart.

Symptoms that point at this:

- The crystal renders differently before and after an editor restart
- It looks flat and washed out no matter how the emissive and opacity are tuned
- `get_triangle_count(lod_index=0)` returns a small number (9,486 here, not the
  mesh's 202,498) — that is the Nanite fallback mesh, and a reliable tell
- `is_nanite_enabled` returns true

**Check `is_nanite_enabled` before building the material, not after.**

The fix is to build the crystal material **Opaque with the Subsurface shading
model**, not Translucent. That is Nanite-compatible, keeps the performance
benefit on a 200k-triangle prop, and matches "frosted white quartz" better than
clear glass does anyway — frosted quartz is not transparent.

Final shape that worked:

- Blend mode **Opaque**, shading model **MSM_Subsurface**, two-sided off
- `QuartzColor` -> Base Color
- `SubsurfaceColor` -> Subsurface Color (slightly cooler and brighter than the body)
- `Opacity` -> Opacity pin, which under Subsurface controls scatter amount, not transparency
- `RoughnessMap` R -> Roughness, `NormalMap` RGB -> Normal
- Fresnel (fed by the normal map) lerped toward 1 for the scatter pin, and
  multiplied by `EdgeGlow` then added to `GlowIntensity` for the emissive rim
- `ThemeTint` x that sum -> Emissive

Disabling Nanite is the other option, but on a 200k-triangle prop it costs more
than it gains, and opaque subsurface looks right.

## Two smaller traps

**Uniform emissive flattens a model.** A constant glow added to every pixel
cancels the diffuse and specular shading that gives form. Keep `GlowIntensity`
low and let a Fresnel-driven rim carry the glow.

**Keep emissive channels under 1 or the hue dies.** `ThemeTint` x
`GlowIntensity` above 1 clips every channel toward white, so the colour washes
out and it reads as the reserved white-hot. Gold at intensity 3.5 looked like
`StateOverride`.

**After an editor restart, wait for textures to stream before judging.** A
freshly restarted editor renders the prop in flat default grey, and the base
texture arrives a little later. Twice that looked like a broken material and was
not.

**A 256px asset thumbnail is a poor judge** of a material built on Fresnel edges
and emissive. Check it in the gallery with real lighting before tuning.
