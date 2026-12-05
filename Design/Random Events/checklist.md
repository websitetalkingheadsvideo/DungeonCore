# Random Events — design checklist

Companion to [Random Events.md](../Random%20Events.md). Build order: [todo/random-events-plan.md](../../todo/random-events-plan.md).

## Design lock

- [x] Random Events = timed boons/banes/choices only (frequency knob)
- [x] Locations = map content at Start Game (not event discovery)
- [x] Map Size Small/Medium/Large = mountain bounds + location counts
- [x] Dig to mountain edge = creates entrance (raw cave mouth)
- [x] Store Entrance module (door + lights) seals breaches
- [x] **Randomness is the one chaos knob** — event roll frequency *and* Hero spawn rate (corrected 3 Dec 2026; docs previously had them as separate settings)
- [x] No separate Random Events tier; `RandomEventsTier` retired
- [x] Independent of Map Size and Difficulty / Crisis Discipline
- [x] **Roll model approved** 3 Dec 2026 — fixed tick, roll at Randomness chance, blocked rolls skipped not banked
- [x] **Targeting + camera model approved** 3 Dec 2026 — fixed / computed / none, resolve before announce, no camera steal on instant events
- [x] **Dungeon Tier approved** 3 Dec 2026 — tier 0–4 from rooms OR core level, `minTier`/`maxTier`, three rate ramps
- [x] **events.json is the catalogue of record** — markdown tables mirror it
- [x] **Catalogue contract settled** 3 Dec 2026 after code review — data / code / doc split; tuning out of the catalogue
- [x] `category` source of truth, `bBane` derived; Choice never counts toward the bane streak
- [x] Bane share = roll category first, then draw inside it
- [x] `maxTier` inclusive; `ScaleBy` cut for explicit magnitude + duration
- [x] Item-dependent rows eligibility-filtered, not pick-then-discard
- [x] `biomeMask` → `themeMask`, sourced from the run theme already on WBP_NewGame
- [x] Target queries REPLACE the five current values (migration noted)
- [x] New pool REPLACES the three DT_RandomEvents placeholders
- [ ] **C++: Dungeon Tier** — expose roomsBuilt / coreLevel to the event system
- [ ] **C++: row struct** — category, delivery, camera, duration, magnitude, fuse, requires, themeMask
- [ ] **C++: `oncePerRun`** needs its own durable `TSet<FName>` (history is 32 and Transient)
- [ ] **C++: location events** — own DataTable, row struct and per-location draw
- [ ] Reconcile bane streak: code hardcodes 3, design says 1/1/2/2 — pick one home
- [ ] Replace MinRunSeconds stopgap with real tier once C++ lands
- [ ] Playtest magnitudes — every number in events.json is a first guess
- [ ] Playtest roll chances (10 / 20 / 40% per 2 min tick)
- [ ] Playtest min distances (entrance ≥8, interior ≥5)
- [ ] Choice slate: confirm soft-pause vs hard pause
- [ ] Fog tell for unrevealed location footprints
- [ ] Mark which catalog events are `bOncePerRun`

## New Game card

- [x] Map Size documented on [New Game.md](../New%20Game.md) (Small / Medium / Large, default Medium)
- [ ] Map Size row built on `WBP_NewGame`
- [ ] Persist Map Size with run settings
- [x] Will FAQ line listed: What does Map Size do?
- [x] Will FAQ already lists Random Events — keep accurate

## Map / locations

- [ ] Bounds gen for 25 / 35 / 49
- [ ] Stamp location footprints at Start Game
- [ ] Reveal on dig contact
- [ ] Entrance-tagged perimeter placement + side spread
- [ ] Expand [locations.md](./locations.md) into a real catalog (tags, footprint size, rewards)
- [ ] Bandit Camp + Infested Cave added as locations — need footprint size and rewards
- [ ] Import / wire Tier A packs from [location-asset-candidates.md](./location-asset-candidates.md) as needed

## Art

- [x] **`Denizen` category and name approved** 4 Dec 2026 ([Denizens.md](../Denizens.md)) — build list in [todo/denizen-characters-plan.md](../../todo/denizen-characters-plan.md)
- [ ] C++: third `EntityKind`, `DenizenRole`, `ArchetypeId` optional, 0–1 active cap
- [ ] `/Game/Denizens/` content folder

See [asset-needs.md](./asset-needs.md) (4 Dec 2026).

- [ ] 6 new characters: bandit fighter ×2, bandit scout, Gollum, hatchling, ghost, starving beast
- [ ] 14 new props (6 arrive inside the Tier A packs)
- [ ] 14 VFX / materials — none exist yet
- [ ] UI: Will ping, world marker, fog-edge marker, choice slate, camera snap-back
- [ ] Download Cave Camp (camp + waterfall), Alien Cave Biome, Abandonned Temple
- [ ] Wall-embedded ore vein variant from `Environments/Crystal_Cave`
- [ ] Decide hatchling colour family; confirm Gollum needs no gallery tier slot

## Store

- [x] **Entrance module** backlog row in [Store.md](../Store.md)
- [ ] Build Entrance: frame + door + lights; seals edge breach
- [x] Documented vs interior Door/archway ([Theme.md](../Theme.md))
- [ ] Cost / unlock TBD

## Random Events runtime

- [ ] Scheduler: fixed tick + roll at `Randomness` chance; blocked rolls skipped, not banked
- [ ] Gates (tutorial, core defense, one-at-a-time, cooldown)
- [ ] Streak rule (no 3rd bane)
- [ ] Event catalog data + first-pass pool
- [ ] Will delivery + fused warning path
- [ ] Choice slate
- [ ] Scaling by dug fraction × core level (effect size)
- [ ] **Dungeon Tier 0–4** from rooms built OR core level, whichever first
- [ ] `minTier` / `maxTier` gate per event; retired events leave the deck
- [ ] Roll-rate multiplier by tier (0 / .5 / .75 / 1 / 1)
- [ ] Bane share cap by tier (0 / 20 / 35 / 50 / 50%)
- [ ] Bane cooldown + max-banes-in-a-row by tier
- [ ] Playtest tier thresholds (2 / 6 / 15 / 30 rooms)
- [ ] Scout party → Invaders intel hook
- [ ] Target queries: `DigFront`, `Worker`, `Room`, `Tunnel:Connecting`, `Item:*`, `Entrance`, `CoreRing`, `Location:*`, `FogEdge`, `Deepest`, `Owner`, `None`
- [ ] Resolve target **before** announce; empty resolve discards the roll
- [ ] Threat-near / reward-far placement bias; no repeat room two events running
- [ ] Camera: no auto-move on instant events (ping + clickable marker only)
- [ ] Camera: auto-pan on fused warnings, frame on choice slates
- [ ] Camera snap-back key (store pose before any auto-move)
- [ ] Fog-edge markers for targets in fog — never reveal fog to show an event
- [ ] More pool events — first pass is not the shipping pool
- [ ] Location-event layer: per-location tables, reactive triggers, unresolved-weight ramp ([location-events.md](./location-events.md))
- [ ] Decide: location events on own timer vs global frequency budget
- [ ] Pick which of the second-pass pool events make v1

## Docs hygiene

- [x] Outline in [Random Events.md](../Random%20Events.md)
- [x] Layout examples under Reference Images (structure only)
- [ ] Cross-link Store when Entrance module lands
- [ ] Tune open questions after first playtest slice
