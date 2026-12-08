# Random Events — asset needs

What the 58 events in [events.json](./events.json) and
[events-locations.json](./events-locations.json) actually require in art. Built
4 Dec 2026 by walking every row against the existing monster families
([Monsters.md](../Monsters.md)), the invader roster ([Invaders.md](../Invaders.md))
and the store items ([store_items.md](../store_items.md)).

## The headline

**The global pool is nearly free. The location events are where all the new art is.**

Of 36 global rows, **25 need no new character or prop** — they reuse existing
monsters, invaders, workers or store items, or they are pure VFX and UI. Of the
22 location rows, **19 need something that does not exist**, because each
location is a place with its own inhabitants.

If art is the bottleneck, ship the global pool first and let locations land
behind it.

---

## Characters

Every new character here is a **Denizen**, not an Invader and not a Defender — category, roles and sheet fields in [Denizens.md](../Denizens.md).

| Needed | Used by | Status | Route |
| --- | --- | --- | --- |
| **Bandit — fighter** (×2 variants) | BanditsReturn, DrunkenNight | **in UE** | `/Game/Denizen/Bandits/Bandit1`, `Bandit2`. Hi3D → CC → AccuRIG + 3D Wrap head |
| **Bandit — scout** | BanditScout | **in UE** | `/Game/Denizen/Bandits/Bandit_Scout`. Lighter kit; reads as sneak |
| **Gollum** | GollumNotices, GollumHunts, GollumSteals | **new, unique** | One-off. Not a family tier — no Worker/Minion/Elite/Boss spread |
| **Hatchling** (small, fast) | EggHatches, ClutchStirs, TakeAnEgg | **new** | Could read as a Mutants-family juvenile and share that colour family |
| **Ghost** | CathedralGhostsWake | **new** | Mesh + translucent material; cheapest new character here |
| **Starving beast** | StarvingBeast | **new** | Large quadruped. Needs a tamed idle as well as a hostile one |
| **Deep horror** | DeepHorror | **optional** | Could reuse `Mutant_Boss`. A distinct silhouette is better but not blocking |
| **Thief / prospector** | Prospector, FallsSmugglers | **in UE** | `Invader.Thief.Common` = **Eva** (`Invaders/Eva/Mesh/SK_Eva`). Lands with that, not as extra work |
| **Dwarven prospectors / surveyor** | VeinProspectors, DwarvenSurveyor | **reuse** | `Invaders/Dwarf/Dwarf_Fighter` already exists |
| Lost traveler, Deserter | LostTraveler, Deserter | **reuse** | Any existing invader mesh. A deserter *is* a raid survivor |
| Invader patrol, scouts | BanditSmokeSignal, ScoutParty | **reuse** | Existing invader parties |
| Monster packs, restless dead | MonsterPack, RestlessDead | **reuse** | Existing families; Undead for restless dead |
| Workers, veteran, stray creature | WorkerTribe, VeteranReturns, StrayCreature | **reuse** | Family workers and minions. Reference families **by name** from the six spawnable, never by enum index, never Goblins |

**Six genuinely new characters**, plus one optional and one already on the
invader backlog.

## Props

| Needed | Used by | Status | Route |
| --- | --- | --- | --- |
| **Alien egg clutch** | EggHatches, ClutchStirs, TakeAnEgg | **new** | **Alien Cave Biome** pack ships eggs and pods ([asset candidates](./location-asset-candidates.md) Tier A) |
| **Biomass creep tile** | BiomassCreep | **new** | Same pack — organic wall/floor pieces |
| **Camp dressing** — campfire, tents, table, bedding | all four BanditCamp rows | **new** | **Medieval Fantasy Cave Camp** pack, Tier A |
| **Waterfall** | all three WaterfallEntrance rows | **new** | Same pack. One import covers camp *and* falls |
| **Cathedral interior** | all three DarkCathedral rows | **new** | **Abandonned Temple**, Tier B. Closest thing in the library to the Dark Cathedral art marked "path TBD" |
| **Lake + island** | all five UnderGroundLake rows | **new** | Water BP from **Sewers Modular** or **Shipwreck Underwater**, Tier A |
| **Raw mana stone** (uncut, pre-claim) | ManaStone | **new** | Small prop. Distinct from the finished `mana_generator`, which is what claiming it gives you |
| **Ore vein, wall-embedded** | OreVein, VeinCollapses, VeinDeepStrike | **part-have** | `/Game/Environments/Crystal_Cave` is already in the project; needs a wall-embedded variant, not a free-standing crystal |
| **Strange relic** | StrangeRelic | **new** | One hero prop, wants to look worth the risk |
| **Great bones** | GreatBones | **new** | Large part-buried skeleton |
| **Sealed door** | SealedDoor | **new** | Walled-up doorway. Distinct from both the Store **Entrance** module and the interior Door/archway in [store_items.md](../store_items.md) |
| **Rubble pile** | TunnelCollapse | **new** | Also covers VeinCollapses. Simplest prop on the list |
| **Bat roost dressing** | BatRoost | **new** | Hanging cluster + guano decal |
| **Rat nest** | VerminNest | **new** | Small; chewed-cable detail at the generator |
| **Mine rails + cart** | OldMineShaft | **new** | Ties to the rails idea in [Future.md](../Future.md) |
| **Spring basin** | UndergroundSpring | **new** | Small; mostly carried by the water FX |
| Loot cache, smuggler stash | AbandonedCache, FallsSmugglers | **reuse** | The **Loot Bait** chest shell already in the store |
| Trap, generator | TrapMisfire, VerminNest, GollumSteals | **reuse** | `beam_trap`, `mana_generator`, `Monster_Generator_v2` |
| Dwarven cut tunnel mouth | VeinProspectors | **reuse** | Breach opening + a timber prop |

**Fourteen new props**, six of which arrive inside the three Tier A packs.

## VFX and materials

Several events have no model at all — they *are* an effect. None of these exist yet.

| Needed | Used by |
| --- | --- |
| Gas cloud | GasPocket |
| Spore cloud | SporeBloom |
| White-hot crystal material | UnstableVein |
| Rising water plane | FloodedSeam, FloodSurge, FallsFlashFlood, LakeRises |
| Ice material on the falls | FallsFrozenOver |
| Mana income tint, up and down | LeySurge, LeyDrought |
| Store glow for a free purchase | LeyEddy |
| Dig-refund sparkle | RichSeam |
| Worker-slowed state | DampRot |
| Translucent ghost material | CathedralGhostsWake |
| Cathedral choir draw | CathedralChoir |
| Bat flock | BatRoost — Niagara, not a character |
| Rat swarm | VerminNest — Niagara, not a character |
| Ley voice at the core | RivalEcho — audio + a core shader pulse, no mesh |

## UI

Nothing here exists, and **every event needs the first two**:

- Will telemetry ping line ([Will.md](../Will.md))
- World marker that pulses at the target and flies the camera there when clicked
- Fog-edge directional marker — for ManaStone, AbandonedCache, OldMineShaft
- Choice slate widget — 13 rows use it
- Camera snap-back binding

---

## Order to build in

1. **Nothing** — ship the 25 reuse-and-VFX global rows. Needs only the Will ping,
   the world marker and a handful of Niagara effects.
2. **Rubble pile, sealed door, great bones, strange relic, raw mana stone** —
   five small props that unlock five more global rows.
3. **Cave Camp pack** — one download, two locations (bandit camp + waterfall),
   seven location rows.
4. **Bandits** — three characters, the biggest single character job on the list.
5. **Alien Cave Biome pack + hatchling** — four location rows.
6. **Gollum + lake water** — five location rows, but Gollum is a one-off character
   and the lake needs a water BP.
7. **Abandonned Temple + ghost** — three location rows.

Steps 1–2 need no character work at all.

## Open

- Does the hatchling join the **Mutants** colour family, or read as its own thing?
  Family-consistency rule in [Monsters.md](../Monsters.md) says pick one and commit.
- Gollum has no tier. Confirm one-off characters are allowed outside the
  Worker/Minion/Elite/Boss structure, and that `L_MonsterTierGallery` does not
  need a slot for him.
- Bandits are humans, so they want 3D Wrap for faces. Confirm that is the route
  before starting three of them.
