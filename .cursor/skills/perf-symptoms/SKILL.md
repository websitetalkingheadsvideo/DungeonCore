---
name: perf-symptoms
description: >-
  Reproduce and diagnose a Dungeon Core runtime problem in Unreal before
  changing code — hitches on first cast, frame rate drops, draw call counts,
  ghosting and shimmer, upscaling and anti-aliasing artifacts, ray tracing
  cost, late-loading textures, sparkle and noise. Use for "it stutters",
  "FPS tanks", "edges shimmer", "textures load late", "first explosion
  hitches". Establishes the repro discipline before any fix.
---

# Reproduce before you fix

The rule that matters: **find the smallest action sequence that exposes the
issue, record it, and verify the fix on that same sequence.** A fix validated
on a different route is not validated.

Related: [lighting-symptoms](../lighting-symptoms/SKILL.md) when the cost is in
lights, [look-dev-symptoms](../look-dev-symptoms/SKILL.md) for LOD popping and
instancing of scattered meshes.

## Hard gate — capture the repro

Before touching anything, write down:

| Field | Example |
| --- | --- |
| Build / config | Development Editor, PIE vs Standalone vs packaged |
| Level | `L_DenizensGallery`, dig map, store placement view |
| Exact inputs | "place spore generator, then cast first trap" |
| Expected vs actual | "steady 60, got a 400 ms hitch on the first cast" |
| Resolution + screen % | fixed, so comparisons are comparable |

PIE and a packaged build have different shader and streaming behavior. Never
report a packaged-build conclusion from a PIE run, or vice versa. If the same
attempt stalls twice, stop and ask for the missing detail rather than guessing
a third time.

Measurement order, cheapest first:

1. `stat unit` — splits Frame / Game / Draw / GPU. This alone tells you whether
   you have a CPU or GPU problem and stops most wrong guesses.
2. `stat gpu` then `ProfileGPU` — which pass costs what.
3. `stat rhi` and `stat scenerendering` — draw calls and primitive counts.
4. Unreal Insights for anything timeline-shaped (hitches, streaming, load).

Then grep `Saved/Logs/DungeonCore.log` for warnings around the failing moment.
Honor the project's long-running-process cap — do not leave a capture running.

If the problem is visual, check transforms, camera, draw order, animation and
render state **before** replacing art.

## Field notes

- **"First explosion stutters" / "hitches the first time I cast"** — compare
  the first occurrence against repeats. This is almost always shader or
  pipeline-state compilation, not game logic. Record compilation, pipeline
  creation and asset reads separately. Check PSO precaching coverage for that
  effect. Replay from a clean start — do **not** delete the user's existing
  caches to test.
- **"Frame rate tanks" / "too many draw calls"** — derive the budget: 1000 / target
  FPS in ms. Compare a slow frame against a normal one on the same route.
  GPU profiling finds costly passes; CPU traces find submission and simulation.
  Then batching for submission, overdraw for layered pixels, streaming for
  residency spikes. Re-check visual quality after, not just the number.
- **"Double image" / "trails behind" / "edges shimmer" / "camera jitter"** —
  pause, pan, then reverse. Inspect jitter, motion vectors and disocclusion in
  the temporal pass. Compare native resolution against the upscaler before
  concluding the upscaler is at fault. Measure base frame rate and input delay
  separately from dynamic resolution.
- **"Sparkles in the dark"** — compare a still frame and a moving camera with
  denoising off and on. Separate sampling noise from history trails. Check
  sampling strategy before increasing ray counts.
- **"Ray tracing is slow"** — confirm hardware support, then isolate cost by
  effect. Separate acceleration-structure build work on instances and meshes
  from the ray queries themselves. Compare RT GI, reflections, shadows and
  translucency **individually**, never as a group.
- **"GPU always busy"** — use the render graph and pass timings to find
  dependencies and memory stalls. Verify resource binding is actually the
  bottleneck before restructuring. Compare on the target hardware, not the dev
  machine.
- **"Textures load late" / "assets stream in"** — inspect mip settings,
  streaming pool size and resident memory after a quick camera turn. Check
  streaming pressure on the weakest target, not the best one.
- **"Stuck state" / "it freezes"** — isolate saves and fixtures, mute audio,
  keep the baseline intact. Try the smallest repro in a fresh level before
  assuming the level is at fault.

## Making the fix

Make the **smallest** change that addresses the observed cause. Add a
regression check when practical. Re-run the recorded repro and report the
direct evidence — before and after numbers on the same route.

If you cannot reproduce it, name the missing condition and the cheapest test
that would distinguish the remaining explanations. Do not infer what happens on
other hardware from one local run.
