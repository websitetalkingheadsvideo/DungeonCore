# Wing separation — what went wrong on the elite, 1 Dec 2026

A two-hour debugging detour on the dark fairy elite. The rig was fine almost the
whole time; the mesh was in two objects and I kept measuring only one of them.
Worth reading before separating wings on the next character.

---

## The bug

Wings were separated from `geometry_0` by selecting whole **connected islands**
— the filter was `ymin > 4 and max|x| > 11`, applied per island. That worked for
the outer two-thirds of each wing, which Hi3D had emitted as its own shells.

**The inner third of each wing was welded into the torso mesh.** It was not an
island, so it was never a candidate. It stayed in `geometry_1`, skinned to body
bones, and therefore could not flap no matter what the wing rig did.

The symptom: a dead-straight vertical line up each wing, with everything
outboard sweeping and everything inboard frozen. That line was the **object
boundary** at X≈12.

## Why it took so long to find

Every metric reached for was scoped to the wings object, so every one of them
came back clean while the user was describing something real:

| Check | Result | Why it was blind |
| --- | --- | --- |
| Coincident-pair gap | ≤3.3 mm | only pairs inside the wings mesh |
| Edge stretch at full stroke | max 1.9 mm | no edge spans two objects |
| Travel jump across an edge | max 14.7 mm | same |
| Weight coverage | 0 unweighted, inner band 90% wing bones | the static part had no wing-bone weights because it was not in the object |
| Custom split normals | real, cleared | a genuine finding, unrelated |
| Pin radius | real, fixed | a genuine finding, unrelated |
| Rotation axis | real, fixed | a genuine finding, unrelated |

Three real bugs were found and fixed along the way, and none of them was the
one the user was pointing at. Fixing them changed nothing he could see, which
made it look like the measurements were lying.

## What would have found it in one step

**Hide the wings and render the body alone.** Wing shapes in that image mean
wing geometry is in the body. Five seconds.

**Ask the user to click the thing that isn't moving and read back the object
name.** The viewport header names the active object. One click settled what
twenty measurements hadn't.

When a user reports a region is static and your numbers say it moves, the
disagreement is almost always about *which object is being measured*, not about
the numbers. Check that before re-deriving the physics.

---

## The corrected separation procedure

1. Label connected components (vectorised union-find over the edge array).
2. Select wing islands by bounding box as before.
3. **Then check for welded remainder:** select by region, not island —
   `y > back_surface and z in wing_band` — and run connected-component analysis
   *on that sub-selection*. Components that reach out to meet the already-
   separated wings are welded wing; small central ones are skirt.
4. Separate, then **join into the wings object** and `remove_doubles` to weld
   inner to outer.
5. **Render the body alone and confirm no wing remains.**
6. Assert `body_after + wings_after == body_before + wings_before`. A small
   excess is expected and correct when cutting through welded geometry —
   Blender duplicates the boundary ring so the body keeps its own surface
   (elite: +562 verts).

Result on the elite: 10 shells → 4 → **2**, one continuous wing per side,
73,125 verts.

---

## Rig lessons

**Put the bone head at the true attachment point.** The first rig hinged at
X ±12.5, the innermost point of the *separated* geometry — which was really the
middle of the wing. After recovering the welded third, the true root was
X ±5.1. A hinge in the wrong place puts the dead zone in the wrong place.

**Check the shape of the dead zone, not just its size.** Displacement is
proportional to distance from the rotation axis, so a *vertical* hinge beside a
tall vertical wing edge leaves a static strip running the full height of the
wing — visually identical to a tear, and invisible to every stretch metric.
A hinge tucked against the back leaves a small patch instead. Report the dead
zone's bounding box, not just the vertex count.

**Scale pin radii to the wing.** `R_PIN=4, R_RAMP=15` units was tuned on the
minion and froze the inner 40% of the elite's 38-unit wing. Express as a
fraction of chain length: pin ~2%, fade out by ~12%.

**Blend the upper/lower chains by elevation, don't switch.** Assigning each
shell to one chain creates a shear seam where the lobes meet. Compute elevation
angle from the shared root and smoothstep between chains across a band (−20° to
+10° on the elite).

**Fore-aft sweep, not up/down.** A vertical-hinge sweep reads as a hovering
insect; an up/down flap on large wings reads as a bird gliding and does not sell
a hover. The elite settled on the same motion as the minion: backward-only
sweep about armature Z, 30° / 13° / 7° across the three joints with 0 / 1 / 2
frame lag, 5 Hz.
