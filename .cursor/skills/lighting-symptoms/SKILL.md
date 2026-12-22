---
name: lighting-symptoms
description: >-
  Translate a plain complaint about Dungeon Core lighting in Unreal ("lighting
  looks flat", "too bright", "shadows are pitch black", "shadows pop",
  "reflections disappear", "everything looks shiny", "objects look like
  they're floating", "corners look dirty", "colors look washed out", "no sense
  of depth", "lights tank FPS") into the specific light, GI, shadow,
  reflection, fog or post-process setting to inspect. Use for mood, exposure
  and flicker work on a level or a gallery slot. Not for material authoring.
---

# Lighting symptom lookup

Diagnostic skill. The level exists; the lighting reads wrong.

Related: [look-dev-symptoms](../look-dev-symptoms/SKILL.md) for surfaces,
[perf-symptoms](../perf-symptoms/SKILL.md) for cost,
[gallery-slot](../gallery-slot/SKILL.md) for a character standing in the dark
in a dev gallery (that is usually a missing slot light, not a lighting bug).

## Hard gate — lock the camera and exposure first

Almost every false lighting bug is auto-exposure. Before comparing anything:

1. Pin the camera. Two saved poses if the complaint spans a transition.
2. Disable auto-exposure, grain, vignette and camera shake for the test.
3. Capture before. Change **one** source or one setting. Capture after.
4. Restore normal settings and walk the route both ways before calling it fixed.

A comparison taken at two different exposures is not evidence.

## Pick one pass at a time

Work in this order, keeping the level playable between passes:

1. **Find the shot** — scale, sightlines, collision. Get a playable view early.
2. **Check the bounce** — pin view and exposure, isolate indirect from direct.
3. **Get close** — evenly lit base color, aligned normals and roughness.
4. **Move a light** — test moving shadows, spill, and leaks through thin walls.
5. **Link cause and effect** — share one pattern between geometry, light and
   reflection so they agree from two angles.

## Field notes

Symptom → what to inspect, in order. Stop at the first thing that explains it.

### Shape and mood

- **"Lighting looks flat" / "room looks flat"** — lock exposure. Motivate the
  light from something visible. Test one directional or one spot in isolation
  for shape. Add fill or rim only if the subject disappears. Compare
  silhouettes in grayscale before reaching for post effects.
- **"Room looks dead" / "lights feel fake"** — check scale and physical light
  units, then color temperature. Match emissive to visible spill. Use IES
  profiles for a real fixture beam and light functions for gobo patterns. Move
  the *receiver* to read the shape.
- **"Dreary" / "gloomy" / "scary"** — one working light, a broken rhythm of
  shadows, small signs of neglect near the player. Keep hazards legible. Check
  the silhouette from the doorway.
- **"Too bright" / "too dark"** — same camera before and after. Lock exposure,
  isolate the offending source, then adjust its reach or its bounce. Keep a
  readable edge on whatever matters. Re-check while moving.

### GI and shadows

- **"Shadows are pitch black" / "dark corners"** — isolate indirect light and
  color bleeding. Compare the same prop in and out of shade. Check seams before
  raising bounce counts.
- **"Light doesn't follow" a moving door or dug tile** — this matters for a
  dig/grid game. Compare a static bake against dynamic GI. Inspect probe or
  radiance-cache staleness. Turn away, reopen, and look again — stale lighting
  shows on the return.
- **"Shadows pop" / "shadows crawl"** — walk across the seam. For cascaded
  shadow maps check cascade blending, resolution and bias before switching
  method. For virtual shadow maps check page invalidation on moving geometry.
- **"Objects look like they're floating" / "feet look detached"** — verify
  physical contact **first**; it is usually a transform, not a shadow. Then
  shadow bias and slope bias for separation. Then contact or screen-space
  shadows. Move the caster off screen to confirm which shadow you are seeing.
- **"Corners look dirty"** — isolate ambient occlusion from direct shadow.
  Check for baked AO double-darkening. Look for halos against bright areas
  while the camera moves.
- **"Light leaks through walls"** — inspect thin geometry, gaps and normal
  direction. A single-sided wall with flipped normals leaks.

### Reflections and atmosphere

- **"Reflections disappear" / "mirror cuts off"** — pan the reflected object
  out of frame. Screen-space reflections lose what is off screen by design.
  Add a reflection capture as fallback, parallax-corrected for a room, planar
  for a genuine flat mirror. Measure ray-traced reflections before enabling.
- **"Everything looks shiny"** — rotate camera and light **separately**. Check
  Fresnel response at grazing angles and roughness for the highlight size.
  Inspect the surface maps before blaming the lighting.
- **"No sense of depth" / "looks pasted on"** — separate near, middle and far
  values with aerial perspective. Try height fog before volumetric fog. For
  light shafts check against the sun and on fast turns. Watch for banding and
  sudden cutoffs.
- **"Outside is too bright" / "indoors glows"** — check sky light occlusion and
  closed geometry. For HDRI lighting confirm orientation agrees with the
  shadow direction.

### Cost and camera

- **"Lights tank FPS"** — repeat the worst camera with small overlapping lights
  disabled. Check light count per tile or per cluster. Only then consider a
  stochastic many-light path, and check it for moving noise and missing
  shadows. Hand off to [perf-symptoms](../perf-symptoms/SKILL.md).
- **"Colors look washed out" / "lights blow out"** — pin exposure and white
  balance **before** touching tone mapping. Check highlight detail. Compare one
  filmic curve, then grading. For auto-exposure verify the EV limits on a
  doorway crossing.
- **"Camera looks cheap" / "too much blur"** — match framing first. Then focal
  length and sensor size, then aperture and shutter. Toggle bloom, flare,
  chromatic aberration, vignette, grain and sharpening **individually**. Keep
  the HUD and store icons sharp.

## Reporting back

Report the camera poses used, what was isolated, frame time on the same route,
and what remains untested. Do not claim an HDR improvement from an SDR display.
Keep the last good bake.
