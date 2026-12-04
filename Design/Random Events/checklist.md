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
- [x] **events.json is the catalog of record** — markdown tables mirror it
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
