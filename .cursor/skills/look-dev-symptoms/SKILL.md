---
name: look-dev-symptoms
description: >-
  Translate a plain complaint about how a Dungeon Core asset LOOKS in Unreal
  ("looks like plastic", "bricks look painted on", "texture repeats",
  "everything looks new", "edges look fake", "scenery pops in", "world feels
  empty", "forest feels dead", "crowds slow things down") into the specific
  material, geometry, LOD or scattering technique to inspect. Use when a mesh
  is already imported and the problem is its appearance, not its import. Not
  for importing, decimating or rigging.
---

# Look-dev symptom lookup

This skill is **diagnostic**, not a pipeline. The asset is already in `/Game`.
The question is which knob to look at first.

Production pipeline lives elsewhere — do not reimplement it here:

| Need | Skill |
| --- | --- |
| Mesh just came out of Hi3D, needs cleanup | [mesh-check](../mesh-check/SKILL.md) |
| Need a tileable PBR texture made | [ai-texture-generator](../ai-texture-generator/SKILL.md) |
| Audit textures already in the project | [texture-audit](../texture-audit/SKILL.md) |
| Find an owned pack asset instead of authoring | [asset-library-lookup](../asset-library-lookup/SKILL.md) |
| Lighting, GI, shadows, reflections, fog | [lighting-symptoms](../lighting-symptoms/SKILL.md) |
| Frame time, hitches, streaming | [perf-symptoms](../perf-symptoms/SKILL.md) |

## Before changing anything

1. **Reproduce the view.** Note the exact camera, the distance, and whether it
   is a gallery slot, a store placement on `BP_DungeonGrid`, or in-level. A
   complaint at gallery distance and the same complaint at play distance are
   different bugs.
2. **Save a baseline.** Screenshot the current frame before you touch a
   parameter. Every comparison below is before/after on the *same* camera.
3. **Change one thing.** Toggle a single map or a single parameter, look, then
   revert. Two changes at once means no information.
4. **Check the log after.** `Saved/Logs/DungeonCore.log` for
   `Failed to find|Failed to load|library (mesh|material) missing` — a
   "looks wrong" report is sometimes a silent load failure, not a look-dev
   problem.

## Test shape before detail

Rotate the untextured mesh on a plain backdrop. Compare outline, gaps,
proportions and the hidden side against the reference **at play distance**.
If the silhouette is wrong, no material work will save it.

Then: reuse good geometry, repair fused joints in Blender, name and separate
moving parts, set pivots. A mill wheel should spin without moving its housing.
Detail only what the player sees.

## Field notes

Each entry is **symptom → what to inspect, in order**. Stop at the first thing
that explains it. Never jump to the last item in a row.

### Surfaces

- **"Looks like plastic"** — check base color for baked-in highlights first,
  then the metallic/roughness pair. Sweep one light across a test strip.
  Inspect the roughness map and its UV scale before touching the shading model.
- **"Bricks look painted on"** — inspect at grazing angles. Normal maps give
  light response; height maps and parallax occlusion give apparent depth. If
  the *outline* is wrong, only real displacement fixes it. Compare silhouette
  and cost from the closest view the player gets.
- **"Fabric looks like metal" / "glass looks solid"** — clear coat for varnish,
  anisotropy for brushed metal, sheen for fibers. For glass check transmission,
  translucency and depth sorting with a backlight behind it.
- **"Texture repeats" / "obvious tiling"** — match texel density across the
  tileable set first. Then triplanar on awkward seams, then anti-tiling or
  stochastic sampling. Watch for new seams at distance and count the extra
  texture reads.
- **"Everything looks new"** — put edge wear at real contact points. Drive
  weathering and grime with curvature masks. For layered materials test
  height-based blending on wetness, dust or moss. Check procedural layers for
  their own repetition.
- **"Edges look fake"** — fix smoothing groups first. Compare a bevel against
  weighted normals under a moving light. Spend geometry on silhouette, not on
  flat faces. For kitbashed modules, confirm a shared grid and scale.

### World and scattering

- **"Scenery pops in"** — walk the transition both ways. Check LOD distances
  and screen sizes, then HLOD, then impostors or billboards. Compare dithered
  transition cost against the overdraw it adds. Nanite only where the mesh
  type actually suits it.
- **"Crowds slow things down"** — instancing vs hierarchical instanced meshes.
  Measure frustum, distance and occlusion culling *before* restructuring
  anything. Check for false occlusion rejection while the camera moves.
- **"Forest feels dead" / "grass looks fake"** — wind animation and vertex
  wind, then interaction. Check two-sided foliage shading, translucency and
  leaf backlighting. For scattering use biome rules and landscape layers rather
  than hand placement. Keep walkable paths readable.
- **"World feels empty" / "can't tell where to go"** — start with one
  meaningful destination. Dress the route to it. Use leading lines, value
  hierarchy and a scale reference. Then hide the clutter and confirm a
  newcomer still finds the way.
- **"World keeps loading"** — test World Partition streaming along a fast
  route. Inspect data layers, level instances and cell boundaries. For PCG
  confirm a repeatable seed. Verify collision and navigation across streamed
  seams.

### Giveaways

- **"Path is too obvious" / "gives away the route"** — remove the unwanted cue,
  then walk the approach without it. Keep the next landing or ladder readable
  while leaving the route to discover. Judge from the player camera, never
  from the editor perspective viewport.

## Reporting back

Say which camera you compared, which single parameter changed, and what you did
**not** test. Distinguish an editor viewport capture from a PIE capture — they
are not the same evidence. Preserve the accepted version until the user picks a
replacement.
