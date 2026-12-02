# Rig axis conventions — CC characters

Established on the dark fairy elite, 1 Dec 2026, after getting the head aim
wrong three times. Everything here is measured, not assumed, and applies to any
character that comes through Character Creator.

---

## 1. CC eye, head and neck bones point BACKWARD

Measured on the elite (armature units, she faces −Y at root identity):

| Bone | Head | Tail | Direction | Dot with facing |
| --- | --- | --- | --- | --- |
| `cc_base_l_eye` | Y −5.34 | Y −0.49 | +Y | **−0.998** |
| `cc_base_r_eye` | Y −5.34 | Y −0.49 | +Y | **−0.998** |
| `head` | Y −0.99 | Y −0.98 | +Y | **−0.988** |
| `neck_01` | Y −0.37 | Y +2.30 | +Y | **−0.985** |

The eye bone **starts at the pupil and runs backward into the skull.** Its head
is the front of the eye; its tail is the back of the socket.

This is a CC convention, not damage. The bones deform correctly and the
rotation ranges are fine. Only the question "which axis points where she
looks" has an unexpected answer: **−Y, never +Y.**

`head` is also only **0.01 units long** — a pure orientation holder with no
usable length. Normal for CC; it just looks like nothing in the viewport.

## 2. Consequences

**Aim constraints must use the negative axis.** Damped Track / Track To in
Blender, Look At in Unreal, aim nodes in Control Rig — all ask which axis
points at the target. Use `TRACK_NEGATIVE_Y`. Using `+Y` points the back of
her head at the target, which looks like she is deliberately turned away.

**Hand-keyed rotation signs feel inverted.** Because +Y runs backward, the
perpendicular local axes are flipped too, so a rotation you expect to raise the
gaze lowers it. Don't reason about the sign — pose by eye, or use an aim
constraint and let it solve.

**Constraints don't survive to Unreal.** They target a Blender object. Bake
them to keyframes and delete the constraints before export. The baked gaze then
points wherever the target stood — fine for a gallery piece, useless for
tracking the player. For runtime tracking, leave the head clean and build the
look-at in Unreal, where the same negative-axis rule applies.

## 3. The trap that cost two hours

I derived the gaze direction from the eye bone, then aimed the eye bone at the
target, then verified by measuring the eye bone against the target. **Error
0.02°, and completely backwards.** A measurement that uses the same assumption
as the thing it checks will always agree with it.

Same failure in a second place the same day: body facing was taken as the
perpendicular to the shoulder line, `(lat.y, -lat.x)`. A line has *two*
perpendiculars and nothing in the numbers says which is the front. The
right-handed one is `up × lat`. The wrong one verified as correct twice.

**Rule: never verify an axis against anything derived from that axis.** Check
it against something independent — the camera, world geometry, or a render.

## 4. Detection procedure (run this, don't assume)

Establish a known-good facing first. The reliable one for these characters:
set `root` to identity, render through `Camera.Front`, confirm she is square
on. Then every bone's aim axis falls out:

```python
AX = {"TRACK_X":Vector((1,0,0)),  "TRACK_NEGATIVE_X":Vector((-1,0,0)),
      "TRACK_Y":Vector((0,1,0)),  "TRACK_NEGATIVE_Y":Vector((0,-1,0)),
      "TRACK_Z":Vector((0,0,1)),  "TRACK_NEGATIVE_Z":Vector((0,0,-1))}

for bn in ("head", "cc_base_l_eye", "cc_base_r_eye"):
    pb = arm.pose.bones[bn]
    M   = pb.matrix.to_3x3()
    D   = (cam.matrix_world.translation - (arm.matrix_world @ pb.head)).normalized()
    scores = {k: (M @ v).normalized().dot(D) for k, v in AX.items()}
    print(bn, max(scores, key=scores.get), scores)
```

A good result is unambiguous — the elite scored +0.996 for `TRACK_NEGATIVE_Y`
and −0.996 for `TRACK_Y`. If the top two scores are close, the facing reference
is wrong, not the bone.

## 5. Check the root bone's baked yaw

Separate issue, same session. Every character in the gallery scene is built to
face `Camera.Front` at root identity. The elite imported 71° off, and the cause
was **a −71.4° yaw baked into the `root` bone by the Mixamo idle**, not the
skeleton.

Diagnostic — all of these were ~identity while `root` was not:

```python
for bn in ("root","pelvis","spine_01","spine_02","spine_03"):
    print(bn, [round(v,3) for v in arm.pose.bones[bn].rotation_quaternion])
# root: [0.812, 0.0, 0.0, -0.584]   <- 71.4 deg
# pelvis/spine: within 0.09 of unit
```

So: **after any CC export, check `root`'s pose rotation at frame 1.** If it
isn't identity, the clip will land the character off-axis, and one counter-
rotation on `root` fixes it for the whole take. Rotating `root` turns the
entire rig; to turn only the torso (what "rotate the hips and shoulders"
actually means) rotate `pelvis` and the spine chain instead.

## 6. Composing a world-space rotation onto a posed bone

Converting a world axis through the bone's **rest** matrix
(`matrix_local.to_3x3()`) is only correct for a bone with no animated parents.
It worked on `root` and silently failed on `hand_r`, where the whole arm chain
had already rotated the frame.

For a bone anywhere in a chain, go through its live pose matrix:

```python
basis = Quaternion(existing_key).to_matrix()
A     = pb.matrix.to_3x3() @ basis.inverted()     # parent pose * rest offset
new   = (A.inverted() @ R_world @ A @ basis).to_quaternion()
```

Recompute `A` per frame — the parents are animated.
