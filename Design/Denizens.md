# Denizens

A third `EntityKind` beside **Defender** and **Invader**. Proposed 4 Dec 2026,
out of the [Random Events](./Random%20Events.md) pool: the pool needs about a
dozen characters that are neither the player's monsters nor raiding adventurers.

**The premise:** the mountain was occupied before the core woke up. Digging into
it finds what already lives there, and some of what lives there can be dealt
with rather than only fought.

## Why not Invader

Invader is a specific job in the defense loop, and these fail every part of it:

| Invader property | Denizens |
| --- | --- |
| Goal is the **core** | None of them want the core. Gollum hunts lone workers; bandits raid tunnels for mana; a hatchling attacks whatever shares its room; a ghost just sits in one |
| Arrives on a **raid wave** at an entrance | Revealed by digging, or wanders in on an event roll |
| Comes in **party comps** (`ScoutDuo`, `FrontBack`) | Alone, or as the fixed population of one location |
| `InvaderLine` = `Common` \| `Paragon`, **surface raids only** | Not surface raids |
| `ArchetypeId` **required**, combat role + **two actives** | A bat flock and a rat swarm have no combat archetype. Forcing one means inventing archetypes to hold nothing |
| Always hostile | Several are absorbable, tamable, or will trade |

And they fail Defender too: no `FamilyId`, no `Tier`, no generator spawns them,
and none belongs in `L_MonsterTierGallery`, which is family × tier.

Squeezing them into either kind would mean weakening that kind's rules for
everything else in it. A third kind leaves both intact.

## Roles

Behaviour varies too much for one bucket, so `DenizenRole`:

| Role | Means | Who |
| --- | --- | --- |
| **Dweller** | Already in the mountain, bound to a location, found by digging | Gollum, hatchling, ghost, deep horror |
| **Squatter** | Holds a location and contests it; acts against the dungeon on its own schedule | Bandit fighter, bandit scout |
| **Drifter** | Wanders in, takes or asks for something, leaves | Thief / prospector, smugglers, lost traveler, deserter, dwarven prospectors, dwarven surveyor |
| **Beast** | Wild animal, no faction, often absorbable or tamable | Starving beast, bat flock, rat swarm, stray creature |

## Sheet fields

On top of the shared schema in [Character-Sheets.md](./Character-Sheets.md):

| Field | Type | Notes |
| --- | --- | --- |
| `EntityKind` | enum | **`Denizen`** — new third value |
| `DenizenRole` | enum | `Dweller` \| `Squatter` \| `Drifter` \| `Beast` |
| `OwnerLocation` | optional name | Set for Dwellers and Squatters; empty for Drifters and Beasts |
| `bUnique` | bool | One per run, named. Gollum only, so far |
| `bHostileOnSight` | bool | Hatchling true; lost traveler false |
| `bAbsorbable` | bool | Feeds the pattern-absorb path |
| `bTamable` | bool | Starving beast only, so far |
| `bAllied` | bool | Runtime state, not authored — a tamed denizen |

Two schema changes this needs:

- **`ArchetypeId` becomes optional.** It is Required for both current kinds. A
  rat swarm has no combat role.
- **The two-actives rule does not apply.** Denizens get **0–1 active**, like a
  Minion. The invader kit templates are for invaders.

## Edge cases

- **A tamed beast stays a Denizen** with `bAllied`, and is *not* promoted to
  Defender. It has no family, no tier and no generator, so it cannot respawn —
  which is the point: a free guardian you can lose for good.
- **The deserter reuses an invader mesh but is a Denizen.** Mesh reuse is not
  category. He hides and bargains; that is drifter behaviour, whatever he used
  to be.
- **Denizens can feed invader systems.** The bandit scout hands the next raid
  your layout, and the camp's smoke signal spawns a real invader patrol. Those
  are interactions between categories, not an argument for merging them.
- **Reputation applies.** Letting a lost traveler go raises it; absorbing him
  lowers it. Denizens touch reputation even though they are not raiders.
- **No gallery slot.** `L_MonsterTierGallery` is canon for family × tier and
  stays that way. If denizens want a viewer, it is a separate one.

## Roster from the event pool

| Character | Role | Status |
| --- | --- | --- |
| Gollum | Dweller, `bUnique` | new |
| Hatchling | Dweller | new |
| Ghost | Dweller | new |
| Deep horror | Dweller | optional; `Mutant_Boss` could stand in |
| Bandit fighter ×2 | Squatter | **in UE** — `Bandit1`, `Bandit2` under `/Game/Denizen/Bandits/` |
| Bandit scout | Squatter | **in UE** — `Bandit_Scout` under `/Game/Denizen/Bandits/` |
| Starving beast | Beast, `bTamable` | **in UE** — `Starving_Beast` under `/Game/Denizen/StarvingBeast/`, in `L_DenizensGallery` at X 3300, `GalleryIndex_6`. 100k tris, 64.7 cm shoulder / 125.5 cm nose-to-tail. Quadruped rig borrowed from a Sketchfab wolf (AccuRIG is biped-only); own skeleton, 58 deform bones, auto weights. Only clip is `Starving_Beast_Anim` (fast walk) — **no idle yet** |
| Bat flock | Beast | **in UE** — three-bat unit, `BP_BatFlock` under `/Game/Denizen/BatFlock/`, in `L_DenizensGallery` at X 1980, `GalleryIndex_7`. 60 cm wingspan, 9,352 tris each (~28k the unit). Each bat plays a 0.4 s flap loop (`Motion/Bat_Flap`); the unit idle is a RotatingMovementComponent tumbling the 45 cm ring on all three axes. **Replaced the Niagara plan 16 Dec 2026** |
| Rat swarm | Beast | **in UE** — five-rat pile, `BP_RatSwarm` under `/Game/Denizen/RatSwarm/`, in `L_DenizensGallery` at X 660, `GalleryIndex_8`. Each rat 48 cm nose-to-tail, 2,162 verts, 1 section, own `Rat_Skeleton` (~10.8k verts the unit). All five play the same 0.250 s run loop (`Motion/Rat_Run`) at staggered `savedPosition` 0.000 / 0.052 / 0.104 / 0.156 / 0.208 so they never run in lockstep — **no idle needed, rats are always running** (Andy, 16 Dec 2026). Three on the floor, two draped across their backs at z 11, which sinks them ~2 cm into the bodies below so the contact reads as grip rather than hover. **Contact is posed, not simulated** — if the overlap reads badly the fallback is one cluster on one rig, hand-animated in Blender. Sketchfab source; the other 13 clips it shipped survive only in `imports/hi3d/Denizens/Rat/rat.blend`. **Replaced the Niagara plan 16 Dec 2026** |
| Thief / prospector | Drifter | already on the invader backlog as `Thief` |
| Smugglers | Drifter | reuse the thief mesh |
| Lost traveler | Drifter | reuse an existing invader mesh |
| Deserter | Drifter | reuse an existing invader mesh |
| Dwarven prospectors | Drifter | reuse `Invaders/Dwarf/Dwarf_Fighter` |
| Dwarven surveyor | Drifter | reuse `Invaders/Dwarf/Dwarf_Fighter` |

Art detail for each: [asset-needs.md](./Random%20Events/asset-needs.md).

## Open

- ~~Name~~ — **"Denizen" approved 4 Dec 2026.**
- ~~Content folder~~ — `/Game/Denizens/<Role>/<Name>`, beside `Monsters` and
  `Invaders`. Build list: [todo/denizen-characters-plan.md](../todo/denizen-characters-plan.md).
- Do Dwellers belong in `events-locations.json` as part of a location's
  definition, or in their own roster that locations reference? Lean: own roster,
  referenced by `OwnerLocation`.
