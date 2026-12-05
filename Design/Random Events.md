# Random Events

Unplanned moments during play—good and bad—that keep a run from feeling scripted. How often one is **rolled for** is set by **Randomness** on the [New Game](./New%20Game.md) card. **Not built in UE yet** — no scheduler, no effects, and the Randomness row isn't on the card yet either.

**Sibling systems:**

| System | Knob / owner | Job |
| --- | --- | --- |
| **Randomness** | Low / Medium / High | **One chaos knob.** How often a random event is rolled for, *and* Hero-tier spawn **chance per spawned defender** ([Monsters.md](./Monsters.md)) |
| **Map Size** | Small / Medium / Large | Mountain dig bounds + pre-placed **locations** |
| **Locations** | Map gen at Start Game | World content the dig reveals ([locations.md](./Random%20Events/locations.md)) |
| **Location events** | Per revealed location | Ongoing events a revealed location fires ([location-events.md](./Random%20Events/location-events.md)) |

Short design checklist: [checklist.md](./Random%20Events/checklist.md). Art this pool needs: [asset-needs.md](./Random%20Events/asset-needs.md). Build plan: [todo/random-events-plan.md](../todo/random-events-plan.md).

## Setting — Randomness

There is **no separate Random Events setting.** **Randomness: Low / Medium / High**
(default **Medium**), set on the [New Game](./New%20Game.md) card and saved with the
game, is the one chaos knob. It drives two things: how often a random event is
rolled for, and the Hero-tier spawn chance in [Monsters.md](./Monsters.md).

The Hero figure is **a chance per spawned defender, not a rate** — it is rolled in
`BP_DungeonGrid.ResolveBody`, has nothing to do with elapsed time, and is not an
event-system field. One Randomness value, read by two unrelated systems.

- Controls **how often** events are rolled, not which ones. Good and bad scale together.
- **Low** = fewer ups and downs. **High** = more swings both ways.

### It is a roll, not a schedule

The scheduler ticks on a fixed interval and **rolls** on each tick. Most rolls
on Low come up empty, and nothing happens — no Will ping, no cooldown. That
keeps event timing unpredictable, which is the point; a flat "one every ten
minutes" is a metronome the player learns to read.

| Randomness | Chance per roll | Expected frequency (placeholder) |
| --- | ---: | --- |
| Low | **10%** | ~1 event per 20 min |
| Medium | **20%** | ~1 event per 10 min |
| High | **40%** | ~1 event per 5 min |

Roll interval: **2 min** (placeholder). The chances above are picked to land on
the frequencies already playtest-flagged, so tune either column.

A roll blocked by a gate (tutorial, core defense, active event, cooldown) is
**skipped, not banked** — no burst of saved-up events when a fight ends.

## Rules

- **Not during the tutorial.** No events fire until the [Tutorial](./Tutorial.md) ends or is skipped.
- **Not during core defense.** Events wait until a fight ends.
- **One at a time.** No stacking; a short cooldown follows each event.
- **No streaks.** Never more than two bad events in a row; the next one is good or neutral/choice.
- **Never fatal.** A bad event can hurt, but can't destroy the core on its own.
- **Scales with the dungeon.** Two separate things scale: **which events are in the deck** (Dungeon Tier, below) and **how big the effect is** (`ScaleBy`, dug fraction × core level). Map Size alone does neither — a Large undug mountain is not “harder events”.
- **Biome-aware.** Some events only happen in certain biomes (see Event pool).
- **Map Size is a separate knob.** A Large undug mountain is not "harder events"; bounds and location counts don't touch the roll.

## Delivery

- [Will](./Will.md) announces each event with one telemetry ping: **what** happened, **why it matters**, **where** — see [Where it happens](#where-it-happens--target-and-camera) for how the place is chosen and what the camera does.
- Bad events with a fuse (e.g. a monster pack approaching) get a short warning first, using Will's scout sense one room ahead.
- Choice events open a small slate (no full-screen modal). **Lean:** soft-pause / slow-mo briefly; hard pause remains open if playtest hates soft-pause.

## Scaling up — Dungeon Tier

A dungeon two rooms old should not take two banes back to back. The gate for
that is **Dungeon Tier**, and the thing to get right is what measures it.

**Not clock time.** Minutes elapsed punishes a careful player and rewards one
who rushes, and it says nothing about whether the dungeon can absorb a hit. Tier
is derived from what the dungeon **is**:

| Tier | Name | Rooms built | or Core level | What opens |
| ---: | --- | ---: | ---: | --- |
| **0** | Seed | 0 | 1 | Tutorial unfinished or under 2 rooms — **no events at all** |
| **1** | Burrow | 2 | 1 | First events: small boons, soft banes |
| **2** | Warren | 6 | 2 | Real threats; placed items now exist to break |
| **3** | Hold | 15 | 3 | Full pool; early trinket boons retire |
| **4** | Deep | 30 | 4 | Late pool at full rate |

**Either column qualifies**, whichever is reached first, so a deep narrow
dungeon advances as well as a sprawling shallow one.

### Two fields, not one

Per event (`minTier` / `maxTier` in [events.json](./Random%20Events/events.json)):

- **`minTier`** — the first tier it can be rolled. This is the "after x rooms" idea.
- **`maxTier`** — the last tier it stays in the deck. **Omit it and the event
  never retires.**

`maxTier` is the half that's easy to miss. A **free mana stone** is a gift at
three rooms and a shrug at forty; **hollow wall** saving one square of dig cost
stops being news. Five rows carry `maxTier: 3` so the late deck isn't diluted with trinkets:
worker tribe, free mana stone, abandoned cache, hollow wall, old mine shaft.

**`maxTier` is inclusive** — the last tier the row still appears in. `maxTier: 3`
means T1–T3, gone at T4.

`ScaleBy` is **cut**. Every row now carries an explicit `magnitude` +
`magnitudeUnit` + `durationSeconds` instead, which is what the effect code
actually needs. The rule that replaces it: **author magnitudes as multipliers or
as fractions of a scaling quantity, never as flat numbers.** `1.5× mana income`
and `0.15 of mana capacity` stay meaningful at tier 4; `+200 mana` does not.

### Three rate ramps

Gating the deck isn't enough on its own — a young dungeon also needs a lower
rate and more recovery time:

| | T0 | T1 | T2 | T3 | T4 |
| --- | ---: | ---: | ---: | ---: | ---: |
| **Roll rate** × Randomness chance | 0 | **0.5** | 0.75 | 1.0 | 1.0 |
| **Share of rolls allowed to be a Bane** | 0% | **20%** | 35% | 50% | 50% |
| **Cooldown after a bane** (min) | — | **6** | 4 | 2 | 2 |
| **Max banes in a row** | — | **1** | 1 | 2 | 2 |

These four rows are **tuning and live in code / run settings, not in the
catalogue.** Shipping them inside `events.json` would mean every content edit
also ships the balance table. They are recorded here as the design intent.

The bane share is what directly answers being slammed: at T1 four rolls in five
can only come up good or neutral, and two banes can never land back to back. A
new dungeon on High Randomness is quieter than a mature one on Low.

## Where it happens — target and camera

Every event resolves a **target** before it is announced. Three classes:

| Class | Where | Examples |
| --- | --- | --- |
| **Fixed** | The location that owns the event | All of [location-events.md](./Random%20Events/location-events.md) — bandits at their camp, eggs in their cave |
| **Computed** | A query run against the live dungeon | Most of the pool: the dig front, a worker, a room, an entrance |
| **None** | Nowhere — it is dungeon-wide | Ley surge, ley drought, damp rot, ley eddy |

**`None` is a real answer.** The income and buff events have no place, so Will
says his line and the camera does not move. Not every event needs a spot on the
map, and forcing one would send the camera somewhere arbitrary.

### Target queries

| Query | Resolves to |
| --- | --- |
| `DigFront` | The square being dug now, or the last one finished. **The default for anything the dig uncovers.** |
| `Worker` | A random worker's current job site |
| `Room` | A random finished room |
| `Tunnel` | A tunnel segment |
| `Tunnel:Connecting` | A tunnel that is an articulation point — cutting it severs a branch |
| `Item:Generator` / `Item:Trap` | A placed store item of that type |
| `Entrance` | An open breach or revealed `Entrance` location. **The default for anything that walks in.** |
| `CoreRing:N` | Within N blocks of the core |
| `Location:<tag>` | A revealed location carrying that tag (`Resource`, `Hazard`, …) |
| `FogEdge` | Undug stone touching a dug tile — close enough to be worth digging to |
| `Deepest` | The lowest dug stratum ([Dungeon Core Levels.md](./Dungeon%20Core%20Levels.md)) |
| `Owner` | The location that owns the event (location events only) |
| `None` | Dungeon-wide; no camera move |

### Eligibility first, then the draw

**Corrected 3 Dec 2026.** An earlier pass had this as pick-then-discard, which
is wrong: a row that cannot possibly apply should never be in the draw. Each row
carries `requires` predicates — `PlacedItem:Generator`, `OpenEntrance`,
`WorkerDigging`, `DugDepth>=2`, `RaidsSurvived>=1` — and those **filter the pool
before the weighted pick**. Vermin nest is not in the deck until a generator is
placed.

What remains after that is a genuine rare failure, handled below.

### Resolve before announcing

**Order matters: resolve the target, then announce.** A query can come up empty —
no workers alive, no generator placed, nothing revealed yet, nothing dug deep.
When it does, **discard the event and skip the tick** (no banking, same as a
gated roll) and take the next-best weighted pick only if one is already
eligible. Announcing first and resolving second gives you Will pointing at
nothing, which is the worst version of this.

Two placement rules on top of the query:

- **Threats land where the player can answer them.** Banes prefer a target
  within reach of the core or of standing monsters; a hostile pack 40 blocks out
  in a dead-end is noise, not pressure.
- **Rewards may land far.** A reward at distance is a reason to dig toward it.
  That asymmetry is the whole point of having both.
- **No repeats.** Never target the same room or tunnel two events running.

### What the camera does

The dungeon camera is player-driven — movable and rotatable — so taking it away
mid-action is a real cost. It gets taken only when the player needs to see the
thing to decide:

| Delivery | Camera |
| --- | --- |
| `Instant`, target `None` | **Nothing.** Will's line only. |
| `Instant`, with a target | **No move.** Will pings, and a marker pulses at the spot; clicking the ping flies there. The player chooses. |
| `FusedWarning` | **Auto-pan**, smooth, not a cut. There is time on the fuse and the player has to see it to react. |
| `ChoiceSlate` | **Frame the target** while soft-paused. The choice is about that thing, so show it. |
| Target in fog | **Marker on the nearest fog edge**, pointing inward. Never reveal fog to show an event. |

- **Snap back.** Store the camera pose before any auto-move and bind a key to
  return to it. Anyone yanked away from a half-finished dig will want it.
- Fog markers answer the obvious question — a free mana stone *in fog* has to be
  findable without handing over the map.

## Systems sketch

| Piece | Job |
| --- | --- |
| **Run settings** | Persist `Randomness` with theme, family and Map Size. **No separate event tier** — `RandomEventsTier` is retired. |
| **Scheduler** | After tutorial hand-off: fixed-interval tick, rolls at the `Randomness` chance; fires when eligible. |
| **Eligibility gates** | Block during tutorial, core defense, active event, post-event cooldown. |
| **Event catalog** | Data defs: id, category, weight, biome mask, once-per-run, scale rule, delivery mode, effect tags, optional target query. |
| **Resolver** | Applies effect, Will ping, optional camera, optional choice slate. |
| **History** | Last outcomes for streak rules and once-per-run. |

### Categories

- **Boon / Bane / Choice** — timed catalog events below.
- **Biome-tagged** — weight 0 unless New Game theme matches.
- **Location-aware (optional)** — may **target** an already **revealed** location or spawn a **transient** prop in fog (e.g. free mana stone). Does **not** place mountain locations; dig / map gen owns that.
- **Location events** — a separate table owned by each revealed location (bandits coming home, a clutch hatching, Gollum hunting). Own triggers, including reactive ones with no timer. Full catalog: [location-events.md](./Random%20Events/location-events.md).

### EventDef (sketch)

```
EventDef:
  Id, Category (Boon|Bane|Choice), Weight
  BiomeMask, bOncePerRun
  ScaleBy: DugFraction | CoreLevel | DugFractionAndCoreLevel | None
  Delivery: Instant | FusedWarning | ChoiceSlate
  Effect tags: EssenceMod, SpawnHostiles, TerrainDamage, IntelBoost, …
  TargetQuery: DigFront | Worker | Room | Tunnel[:Connecting] | Item:<type> |
               Entrance | CoreRing:N | Location:<tag> | FogEdge | Deepest | Owner | None
  (see Where it happens; resolved before the announce, empty result discards the roll)
```

### Runtime flow

1. Timer elapses → check gates.
2. Weighted pick from eligible defs (streak, once-per-run, biome).
3. `FusedWarning` → Will scout line → delay → resolve.
4. `ChoiceSlate` → small slate → resolve on choice.
5. Apply effects → cooldown → restart timer.

### Out of v1

- Coupling event strength to reputation / danger meter (revisit after playtest).
- Events that invent new permanent mountain locations (use Map Size placement instead).

---

## Map Size and locations

Locations are **world content**, not Random Events. Full placement rules live with the location catalog; summary here because Start Game wires both.

### Map Size (New Game)

**Map Size: Small / Medium / Large** (default **Medium**). Saved with the game. **Not built** on the card yet.

Hard dig **bounds** = **side of the mountain**. You cannot expand past the envelope. Odd sizes so the **3×3 core** sits dead-center. Vertical depth stays on **core strata** ([Dungeon Core Levels.md](./Dungeon%20Core%20Levels.md)), not this knob.

| Size | Horizontal bounds (blocks) | World (UU) | Pre-placed locations | Entrance-tagged among them |
| --- | --- | --- | ---: | ---: |
| Small | **25×25** | 7500² | **3** | **1** |
| Medium | **35×35** | 10500² | **5** | **1–2** |
| Large | **49×49** | 14700² | **8** | **2–3** |

1 block = 10 ft = **300 UU** ([General.md](./General.md)).

### At Start Game

1. Carve the mountain interior to Map Size bounds.
2. Place the powered 3×3 core at center.
3. Roll and **stamp** location footprints into undug stone (count from table).
4. Player digs; when the dig front hits a reserved footprint, the location **reveals**.

Layout examples only (not a style guide):

- Start (fog + two pockets): [start-map-two-locations-example-v1.png](<./Reference Images/Random Events/start-map-two-locations-example-v1.png>)
- Mid/late built-out: [built-dungeon-layout-example-v1.jpg](<./Reference Images/Random Events/built-dungeon-layout-example-v1.jpg>)

Scratch location concepts: [locations.md](./Random%20Events/locations.md). Asset candidates: [location-asset-candidates.md](./Random%20Events/location-asset-candidates.md).

### Placement constraints (v1)

| Tag | Rule |
| --- | --- |
| `Entrance` | Footprint on **mountain perimeter**; surface path when revealed. ≥1 per run. |
| `Interior` | Undug volume except exclusion zones. |

- No overlap with core or other locations (padding ≥ 1 block).
- Min distance from core (placeholders): entrances ≥ **8** blocks; interior ≥ **5**.
- Multiple entrances: prefer different perimeter sides (N/E/S/W).
- Optional biome filter from New Game theme.
- Locations do not auto-connect; the dig graph is player-made.

### Entrances (dig + store)

Mountain edge is the hard bound, but digging **into** an edge cell **opens an entrance** (does not fail).

| Kind | How | Default |
| --- | --- | --- |
| Pre-placed `Entrance` location | Reserved on perimeter at start | Reveals when dig reaches it |
| Player-cut breach | Dig any mountain-edge cell from inside | **Raw cave mouth** — invaders can path in |

**Store: Entrance module** (new backlog item for [Store.md](./Store.md)):

- Place on a breach / edge opening: **frame + door + light sources** (theme shells later).
- **Cave mouth alone** is valid at first; invaders can enter.
- **Closed door** seals that entrance so the player can dig/build without raids through that hole.
- Distinct from interior **Door / archway** room thresholds ([Theme.md](./Theme.md), [General.md](./General.md)).

---

## Catalogue contract

Settled 3 Dec 2026 after a code review of the first `events.json`. What belongs
where, so a content edit never ships a balance change:

| Part | Home | Why |
| --- | --- | --- |
| Event rows: id, display, weight, category, target, tier, magnitude, duration | **data** — [events.json](./Random%20Events/events.json) | Content |
| Gate order, cooldown, bane streak | **code** | `EvaluateGates` already owns the order |
| Resolve algorithm (eligibility, empty-resolve behaviour) | **code** | Algorithm shape, not content |
| `category` / `delivery` / `camera` / `trigger` / state enums | **code** | UENUMs |
| Per-tier rate, bane share, bane cooldown | **code / run settings** | Tuning |
| Roll interval + Randomness chances | **code** (already `constexpr`) | This doc is the record only |
| `where` prose, effect text, all notes | **doc** — this file | `where` restates `target` and would drift from it |
| Expected time between events | **derived** | interval ÷ chance; authored, it lies after the first edit |

Against `FDungeonRandomEventRow` as it stands — `DisplayName`, `bBane`,
`Weight`, `Target`, `Cell`, `MinRunSeconds`, `MinDefenders` — every row in
`events.json` fills those seven flat, and parks everything else under a
`proposed` object that needs C++ first. **The row name is the event key**; there
is no separate key column. The pool **replaces** the three placeholder rows:
`LeySurge` stays, `DeepHorror` stays, `BatInvasion` is superseded by `BatRoost`.

The 16 target queries **replace** the five current `Target` values, they are not
added alongside. Migration: `Global`→`None`, `Core`→`CoreRing:0`,
`Breach`→`Entrance`, `RandomRoom`→`Room`, `ExplicitCell`→ keep using the
`Cell` column.

### Decisions this raised

1. **`category` is the source of truth; `bBane` is derived** (`category == Bane`)
   until a category enum exists. A **Choice never counts toward the bane streak**,
   however risky — streak protection exists to stop unasked-for punishment, and
   the player opted into the downside.
2. **Bane share rolls the category first, then draws a row inside it.** A weight
   nudge cannot enforce a share: add ten banes and the ratio silently moves. If
   the chosen category has no eligible row, re-roll the category once, then skip
   the check.
3. **`maxTier` is inclusive** — last tier the row appears in.
4. **`ScaleBy` is cut**, replaced by explicit magnitude (see Dungeon Tier above).
5. **Duration is its own field.** `delivery` is how the player finds out;
   `durationSeconds` is how long it lasts. Ley drought is `Instant` delivery,
   180 s duration.
6. **Item-dependent rows are eligibility-filtered**, never picked and discarded.

### Still unresolved

- **Dungeon Tier needs C++.** Nothing in the event system can read `roomsBuilt`
  or `coreLevel`. Until it can, `MinRunSeconds` / `MinDefenders` approximate it
  per row (0/300/900/1800 s, 0/2/5/10 defenders) — a stopgap that leans on
  clock time, which is the measure this design rejects. Not the intent; replace it.
- **`oncePerRun` has no durable store.** History is 32 entries and `Transient`,
  so a long run forgets and re-fires. Needs its own `TSet<FName>`.
- **Location events are blocked** on there being any location system at all.

### Biome resolved as theme

`biomeMask` had nothing to select on, but the concept already exists under
another name: the **run theme** chosen on `WBP_NewGame` and saved with the run
([Theme.md](./Theme.md)). Renamed `themeMask`, values `Gothic`, `GoblinTunnels`,
`FungalWarren`, `SunkenRuins`. No new concept needed — the event system just
needs read access to the theme. Empty mask = eligible under any theme.

Families, where an event grants or spawns one: by **name only**, from the six
spawnable ones — Orcs, EvilFairies, Fungal, Spiders, Undead, Mutants. Never by
`ECharacterFamilyId` index, which has seven entries in a different order, and
never `Goblins`, which has no spawn art.

## Event pool (first pass)

Target column uses the queries in [Where it happens](#where-it-happens--target-and-camera). **More events still wanted** — this is a first pass, not the shipping pool.

### Boons (good)

| Event | Effect | Where it happens | Tier |
| --- | --- | --- | ---: |
| **Wandering worker tribe** | A small group of workers from a family joins the dungeon for free | Walks in through an entrance — `Entrance` | T1–T3 |
| **Free mana stone** | A mana stone appears in fog; dig to it to claim a generator (ties to [Future.md](./Future.md) mana generators) | In fog beside a tunnel; dig to reach it — `FogEdge` | T1–T3 |
| **Ore vein** | Next dig hits a vein: essence burst or rare material (ties to Future.md ore veins) — or targets a revealed Resource location | Worker uncovers it while digging, else a revealed vein — `DigFront` → `Location:Resource` | T1+ |
| **Ley surge** | Essence income boosted for a few minutes | Dungeon-wide — camera stays put — `None` | T1+ |
| **Stray creature** | A lone creature wanders in and can be absorbed for a new pattern | Walks in through an entrance — `Entrance` | T1+ |
| **Abandoned cache** | Old loot found in fog; usable as invader bait | In fog beside a tunnel; dig to reach it — `FogEdge` | T1–T3 |
| **Bat roost** | A dug tunnel opens into a bat colony. Leave it and the bats stay as free scouts, lifting fog around the entrances and pinging anything that comes in; clear it and you get the room back. Guano feeds a Fungal Warren bonus | Worker uncovers it while digging — `DigFront` | T1+ |
| **Underground spring** | A small permanent mana trickle appears in that room | One finished room, at random — `Room` | T1+ |
| **Hollow wall** | The next dig breaks into an already-open chamber: free room space at no mana cost | Worker uncovers it while digging — `DigFront` | T1–T3 |
| **Veteran returns** | A worker thought lost walks back in, a level up | Walks in through an entrance — `Entrance` | T2+ |
| **Great bones** | Something large died here long ago; absorbing it raises one monster pattern a tier | Worker uncovers it while digging — `DigFront` | T2+ |
| **Ley eddy** | The next store purchase is free | Dungeon-wide — camera stays put — `None` | T1+ |
| **Rich seam** | For a short window, digging *refunds* mana instead of costing it | Worker uncovers it while digging — `DigFront` | T1+ |

### Banes (bad)

| Event | Effect | Where it happens | Tier |
| --- | --- | --- | ---: |
| **Tunnel collapse** | A dug tunnel section caves in and must be re-dug. Prefers a *connecting* run, so a whole branch of the dig graph is cut off until it is cleared; anything out on the far side is stranded and walks home the long way or not at all | A tunnel linking a whole branch — `Tunnel:Connecting` | T2+ |
| **Wandering monster pack** | Hostile pack enters from fog/an open entrance and heads for the core (warning first) | Walks in through an entrance, else In fog beside a tunnel; dig to reach it — `Entrance` → `FogEdge` | T2+ |
| **Ley drought** | Essence income reduced for a few minutes | Dungeon-wide — camera stays put — `None` | T1+ |
| **Scout party** | Invader scouts map part of the dungeon; the next raid knows the layout ([Invaders.md](./Invaders.md)) | Walks in through an entrance — `Entrance` | T2+ |
| **Unstable vein** | A crystal vein in a wall overloads; white-hot zone state until fixed | One finished room, at random, else A random tunnel stretch — `Room` → `Tunnel` | T2+ |
| **Flooded seam** | Water seeps into the lowest dug row; those rooms are unusable until drained (Sewers water BP) | Lowest stratum dug so far — `Deepest` | T2+ |
| **Gas pocket** | The dig front breaks into foul air — warning first, then that room is lethal until it vents | Worker uncovers it while digging — `DigFront` | T1+ |
| **Vermin nest** | Rats chew a placed generator; it is offline until repaired | At a placed generator — `Item:Generator` | T2+ |
| **Trap misfire** | A placed trap flips friendly and hits your own monsters until it is reset | At a placed trap — `Item:Trap` | T2+ |
| **Prospector** | A lone human slips in, robs a vein or cache and leaves. Catch him before he reaches an exit or the resource is gone | Walks in through an entrance, else a revealed vein — `Entrance` → `Location:Resource` | T2+ |
| **Damp rot** | Workers at half speed for a few minutes | Dungeon-wide — camera stays put — `None` | T1+ |
| **Something answers** | Digging deep wakes a lower stratum; a monster from it wanders up ([Dungeon Core Levels.md](./Dungeon%20Core%20Levels.md)) | Lowest stratum dug so far — `Deepest` | T3+ |

### Choices (mixed)

| Event | Choice | Where it happens | Tier |
| --- | --- | --- | ---: |
| **Strange relic** | Absorb for a big essence gain, but it draws stronger invaders | Worker uncovers it while digging — `DigFront` | T2+ |
| **Lost traveler** | Let them go (reputation up) or absorb them (essence, reputation down) | Walks in through an entrance — `Entrance` | T1+ |
| **Rival echo** | A faint ley voice offers a trade: territory now for a debt later | At the core — `CoreRing:0` | T3+ |
| **Deserter** | A raid survivor is hiding in the tunnels: absorb him for essence, or spare him and he feeds the next raid bad intel | One finished room, at random — `Room` | T3+ |
| **Dwarven surveyor** | He knows the mountain. Pay a large fee to reveal every unrevealed location footprint, or send him away | Walks in through an entrance — `Entrance` | T2+ |
| **Starving beast** | Something hungry is at an entrance: feed it mana and it guards that way for free, or refuse and it comes in hostile | Walks in through an entrance — `Entrance` | T2+ |
| **Sealed door** | A walled-up door in the stone. Open it (loot or hazard, unknown) or wall it up again for a small mana refund | Worker uncovers it while digging — `DigFront` | T2+ |

### Biome-specific

| Biome | Event | Where it happens | Tier |
| --- | --- | --- | ---: |
| Gothic | **Restless dead**: a crypt wall cracks; undead wander out (fight or absorb) | One finished room, at random — `Room` | T2+ |
| Goblin Tunnels | **Old mine shaft**: a rail line found in fog (ties to Future.md rails) | In fog beside a tunnel; dig to reach it — `FogEdge` | T1–T3 |
| Fungal Warren | **Spore bloom**: spores spread; slows everyone in affected rooms for a while | One finished room, at random — `Room` | T2+ |
| Sunken Ruins | **Flood surge**: water rises in low rooms; some tiles cut off temporarily | Lowest stratum dug so far — `Deepest` | T2+ |

---

## Open questions

- Frequency numbers are placeholders; tune in playtest.
- Soft-pause vs hard pause for choice slates — lean soft-pause.
- Are some events one-time per run (e.g. Rival echo)? **Lean yes** for named story beats; mark `bOncePerRun` in catalog.
- Fog tell for unrevealed location footprints (none / subtle ley glint) — TBD.
- Exact Store cost and unlock for Entrance module — TBD with Store pass.
