# Measuring character height in Unreal — what not to trust

## The trap

`ActorTools.get_actor_bounds` on a SkeletalMeshActor does **not** give you the
character's feet. The box bottom sits near where the feet would be in the
*reference pose*, so for any character playing a hover, flight, or dive
animation the box extends well below the actual lowest geometry.

Observed in the Evil Fairies tier gallery: all four dark fairies measured a
bounds bottom of 0.7–32 cm, which read as "feet on or near the floor." A
matched-distance render showed every one of them hovering roughly a foot up.

Consequences:

- "Clearance above floor" derived from bounds min is meaningless.
- "Body height = bounds max − bounds min" is inflated, and inflated by a
  different amount per character depending on pose.
- A floor trace confirming the floor is at z = 0 does **not** validate the
  bounds bottom. Both numbers were right on their own terms and the conclusion
  drawn from pairing them was still wrong.

## What to do instead

Measure from a render, which is the only reference in the editor that cannot
disagree with what the person is looking at.

1. `SetCameraTransform` / `CaptureViewport` with an explicit
   `captureTransform`, camera square-on to the character
   (`yaw 90` looking +Y, `pitch 0`).
2. Calibrate pixels to centimetres with `WorldPosToScreenCoords` on two world
   points on the same vertical line, e.g. z = 0 and z = 300. A straight line in
   3D projects to a straight line in 2D, so two points define the whole mapping.
   Depth is what sets the scale, so one calibration covers every actor at the
   same Y.
3. Read the head top and foot bottom off the image and convert.

For characters whose silhouette top is a weapon or wings rather than the head
(glaive, staff, sword, wing tips), get the head's fraction of the silhouette
once from the source blend file, then apply it to measured values.

For stature independent of the current animation, `SkeletalMeshTools.get_bounds`
returns reference-pose local bounds — useful for a character stuck mid-dive,
though it still includes weapons and wings.

### Comparison renders

Five separate captures at an identical camera distance, composited side by side
with a foot ruler, beat one wide shot of the whole row. At 90° FOV a row 13 m
wide forces the camera close enough that the end characters are ~1.4× further
from the lens than the centre one, and perspective dominates scale.

### CaptureViewport practicalities

- All three of `captureTransform`, `annotations` and `bShowUI` must be passed
  explicitly; omitting any one errors with "needs a default value". Pass
  `annotations` with every field zeroed and `classFilter: null` to disable the
  overlay.
- The returned PNG is base64 in the tool result and is far too large to read
  inline — it lands in a temp file. Pull the `"data"` field out with a regex and
  decode it rather than trying to read the result.
- The viewport is 2742 × 860 here, a 3.19:1 aspect, so vertical span is only
  about 31% of the horizontal. Size the camera distance off the *vertical* span:
  `v_span = 2 * dist * (860/2742)` at 90° FOV.

## The actual lesson

This is the wing-separation failure again in different clothing, and the shared
cause is not a bad axis or a bad tool — it is **treating a derived number as
more authoritative than what the person is telling me they can see on screen.**

In both cases:

- Every metric I had was self-consistent and scoped to the wrong thing.
- The person reported the correct answer early and repeatedly.
- I re-derived and re-verified inside the same blind frame instead of reaching
  for an independent reference.

When a report from the person contradicts a measurement, the measurement is the
suspect party. Go and look — render it, screenshot it, crop it — before
defending the number. One capture would have cost a minute at the point where he
first said the fairies were not touching the floor.
