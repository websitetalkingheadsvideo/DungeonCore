# Opening Trailer

**Status:** parked, not started (10 Dec 2026). Concept and research only — nothing built, no
assets made, no Blender or Unreal work done. Written so this can be picked up later without
redoing the research.

An announce / opening trailer. Not gameplay, not a feature of the game — a separate piece of
work that borrows the game's assets.

## The idea

The camera starts outside, on the mountain the dungeon is inside, and flies in to the entrance.
Cut inside, then a run of short beats that each show one thing the game does.

## Shot list (first pass)

| # | Shot | Shows | Assets | New work |
| --- | --- | --- | --- | --- |
| 1 | Establishing | The mountain in its valley, camera moving in to the entrance door | Mountain exterior, valley, fog | **The mountain exterior.** Everything else from existing libraries |
| 2 | Workers digging | Dark fairy workers cutting a tunnel | `dark_fairy_worker` + pickaxe | A dig animation (the grip and idle already exist) |
| 3 | Core room | The crystal core, theme lighting, wall lamps | Core, theme assets | Camera and lighting only |
| 4 | Monster spawn | A monster walks out of the monster generator | `Monster_Generator_v2`, one monster | Walk-out timing; generator already has its emission layer |
| 5 | Party enters | A small party of invaders coming in | 3 regular invaders | Camera and timing |

Shots 2–5 are Unreal Sequencer work with assets that already exist. The real cost there is
camera and timing, not modelling.

Party size is **3 regular invaders** — that is a canon level 1 raid
([Invaders.md](./Invaders.md)): 3 regulars, or 1 Paragon.

## Reference image

`Design/Reference Images/Mountain/mountain_exterior_ref_v1.png` — generated (Firefly / Gemini),
10 Dec 2026.

Shows: a single rounded mountain rising straight out of flat country, snow on the peak, a small
arched door part way up the face with a switchback path to it, conifer forest and a river in the
foreground, ground fog at the treeline, flat overcast light.

## Decided

- **This is trailer-only work.** The trailer mountain is a solid exterior — no basin cavity, no
  grid alignment, nothing matched to the dungeon generator. The cut happens at the door, so the
  inside never has to line up with the outside.
- **The mountain is the only bespoke mesh in shot 1.** Conifers, rocks, river banks and ground
  cover come from the Fab library and the packs in `H:\Unreal Assets`, on an Unreal landscape with
  volumetric fog. Nothing in the valley needs to be generated or modelled from scratch.
- **Don't let this pull the game off course.** Nothing here blocks or changes game work.

## Open

- Does the fly-in carry through the door in one unbroken move, or hard cut at the threshold?
- Does the trailer mountain also become the in-game exterior? The game needs one eventually
  (the exterior is visible from the overview), but a hero shot wants far more detail than
  gameplay does. Possibly one mesh, two LOD budgets.
- How many beats, and how long. Five shots is a 30–45 second piece.
- Music and sound.
- Rendered out of Unreal's Movie Render Queue, presumably.

## Research notes: "How to Make 3D Environments with AI for Unreal and Blender"

Unreal Sensei, posted 10 Dec 2026, 70 min, sponsored.
<https://www.youtube.com/watch?v=SIwSZn8RBgs>

Two separate things bundled in one video:

1. **Marso** — a paid cloud service with a Blender add-on and an Unreal plugin: image to 3D, and
   PBR material / texture generation. <https://marso.app>
2. **sensei-environment-workflow** — a free MIT agent workflow that drives Blender over the
   Blender MCP and builds a whole environment to match one reference image, with an optional
   Unreal export (Nanite + material instances).
   <https://github.com/UnrealSensei/sensei-environment-workflow>

### What it is good for here

**Shot 1, and only shot 1.** "Build a scene to match one reference image, light it to match the
image, export to Unreal" is what an establishing shot is. Its reference-comparison and lighting
loop is the product, not overhead.

### What it is not good for

- **The in-game mountain.** The workflow's own routing rule models base structure by script and
  reserves AI generation for detail-dense or organic objects. A mountain shell is base structure,
  so the generation half of the video would never touch it.
- **Characters.** The video has no rigging or animation step at all. It does not touch the
  expensive parts of our pipeline — AccuRIG / CC skeletons, wing separation, the frame 1 A-pose,
  finger weights, the CC hand grip. Hi3D into CC still wins there.
- **Anything needing a skeleton.** Image-to-3D output is unrigged.

### Cautions, if we ever install it

- **Install it in its own project root, never in `E:\Dungeon Core`.** It writes its rules into a
  root `CLAUDE.md` that loads every session, and one of them is *"never reduce a generated mesh in
  Blender: no decimating."* That is the opposite of the character import recipe. Build the
  environment in a separate folder and bring the finished export into the game project.
- It commits to git at every phase checkpoint, and wants Git LFS. Git writes inside the project
  folder currently fail from the agent side without delete permission on the folder.
- Its own docs say **running without Marso is untested** — the default route (Tripo generation,
  Retopology, Retexture) all goes through the paid service.
- **Marso's price is not stated** anywhere in the video or either repo.

### Separately worth a look

Marso PBR on its own, ignoring the environment workflow — it would replace the diffuse-to-maps
program with physically based output, and its Unreal plugin could tint store props without a
Blender round trip. Video chapters 13:59 and 56:02.

### Housekeeping

A partial, failed clone was left at `E:\Dungeon Core\tmp\sensei-test\` — safe to delete.
