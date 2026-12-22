---
name: game-feel-symptoms
description: >-
  Translate a plain complaint about how Dungeon Core MOVES or FEELS into the
  animation, IK, timing or camera thing to inspect — "jump feels floaty",
  "jump gets eaten", "feet slide", "turns look robotic", "hit feels weak",
  "needs more juice", "character feels stiff", "camera feels drunk",
  "explosions hide the action", "can't see the invaders". Use after a
  character is imported and rigged and the problem is motion, not import.
---

# Game-feel symptom lookup

Diagnostic skill for motion and impact. The rig works; it reads wrong.

Import and rigging live elsewhere — do not duplicate them:
[cc-ue-character-import](../cc-ue-character-import/SKILL.md) for CC FBX and
TempMotion idles, [mesh-check](../mesh-check/SKILL.md) for skeleton fitting and
binding in Blender. Animations are never authored or "fixed" in Blender.

## Before changing anything

Identify, and state in chat:

- the controller driving movement, and whether **root motion** or the
  controller owns displacement
- the skeleton and rig scale
- the transition that actually contains the complaint

Then preserve gameplay timing and collision unless changing them *is* the
request. Try a small timing or pose change on existing assets before asking for
new animation.

Compare old and new from the **same playable camera**. Look for sliding feet,
snapping at loop boundaries, hand offsets and input delay.

## Break a complaint into phases

"Feels floaty" is never one thing. Split the action and find the **first**
mismatch:

| Action | Phases |
| --- | --- |
| Jump | anticipation, launch, ascent, apex, descent, landing, recovery |
| Attack | wind-up, contact, recovery |
| Turn | start, settle, reversal |

Fix the first bad phase and re-watch. Do not tune all seven at once.

## Field notes

### Input and timing

- **"Jump gets eaten" / "jump doesn't register" / "just left the ledge"** —
  record button-down, ledge exit and landing times. Input buffering remembers
  an early press just before landing; coyote time accepts a late press just
  after leaving ground. Test one frame on either side of each window, consume
  each press **once**, and confirm a held input never grants a second jump.
- **"Swing locks too soon" / "aim until contact"** — split wind-up, contact and
  recovery. Sample steering through contact, then commit. Replay inputs just
  before and just after contact. Check collision with animation disabled to
  separate the two.

### Animation

- **"Feet slide" / "hands miss"** — check retargeting and root motion first;
  this is usually a scale or root-displacement-applied-twice bug, especially
  after a CC export. Then foot IK for stairs and uneven dig tiles, full-body IK
  for a reach involving the hips. Check turns and misses for snapping.
- **"Turns look robotic"** — inspect the state machine and blend spaces at
  start, stop and reversal. Layer additive corrections rather than authoring
  new clips. Look at the first moving frame and the last planted foot.
- **"Character feels stiff"** — identify the part that should **lag** the main
  gesture. Start with secondary motion on a loose strap or tail. Check
  collisions and reset poses before adding cloth or hair dynamics. For faces,
  check blink and expression at actual camera distance, which for a gallery
  slot is much closer than in play.
- **"Falls feel weightless"** — check scale, contact and physics time step.
  Consider a ragdoll for the impact while keeping recovery controllable.

### Impact

- **"Hit feels weak" / "needs more juice"** — pick **one** moment. Anticipation,
  a brief hit stop, then follow-through. Use pose and easing to sell weight
  before adding effects. Layer impact VFX, then screen shake, only if the
  result stays readable. Keep controls responsive and confirm a **miss**
  produces no hit feedback — that is the most common bug here.
- **"Explosions hide the action"** — separate impact timing from the cloud.
  Isolate flash, debris and decay. Check the effect against walls and on
  repeated hits for overdraw, obscured cues and unbounded debris.

### Readability

- **"Can't see the invaders" / "I lose track of it"** — freeze the busiest
  frame, then scrub the fastest movement. If the target disappears while
  **still**, it is local contrast — simplify the background behind it. If it
  disappears in **motion**, compare trail length, camera tracking and blur one
  at a time. Confirm the player can tell where contact happened with effects
  off entirely.
- **"Camera feels drunk" / "sluggish"** — separate simulation jitter from
  camera smoothing. Add a little look-ahead toward travel. Test stops,
  reversals and corners with shake disabled. Compare the target's screen
  position and its time to settle.

## Reporting back

Show the matching before/after moments from one camera, say which phase you
changed, and name what still needs human judgment. Timing is a taste call — give
the user the comparison, not a verdict.
