# Random Events — implementation plan

> Design source of truth: [Design/Random Events.md](../Design/Random%20Events.md). Short checklist: [Design/Random Events/checklist.md](../Design/Random%20Events/checklist.md). Map, Map Size, locations and entrances: [map-plan.md](./map-plan.md).

**Goal:** Ship a gated Random Events scheduler with Will delivery, using the Randomness setting, then grow the event pool.

**Architecture:** Random Events is a separate timer/catalog/resolver that never places mountain locations. Targets query the map (revealed locations, entrances, deepest stratum) and resolve before announce. The map is built in [map-plan.md](./map-plan.md).

**Tech stack:** Unreal Engine 5, Dungeon Core C++ (authoritative), Blueprint UI (`WBP_NewGame`), Will telemetry.

**Global constraints:**

- **Randomness is one knob**: event roll frequency + Hero spawn rate. Do not split them, and do not merge either into Map Size or Difficulty
- No `.uasset` / `.umap` edits by agent tooling that bypasses project workflow
- Prefer delegates over Tick for event scheduling

---

## Phase 0 — Docs

- [ ] Confirm Will FAQ lines for Random Events

## Phase 1 — Run settings (Randomness)

- [ ] Retire `RandomEventsTier` — the scheduler reads `Randomness`; migrate any saves that already wrote it
- [ ] Smoke: raising Randomness raises **both** Hero spawn rate and event roll rate

## Phase 2 — Scheduler (empty catalog OK)

- [ ] `RandomEventScheduler` (or equivalent subsystem/component): timer from Low/Med/High placeholders
- [ ] Gates: tutorial, core defense, active event, cooldown
- [ ] History buffer for streak rule
- [ ] Debug cheat: force fire next / force category
- [ ] PIE: Medium tier fires only after tutorial; blocked during defense

## Phase 3 — Catalog + resolver (first-pass pool)

- [ ] Data assets / table for EventDefs from [Random Events.md](../Design/Random%20Events.md) pool
- [ ] Weighted pick with theme mask + `bOncePerRun` + streak
- [ ] Resolver applies one Instant boon and one Instant bane end-to-end (e.g. Ley surge / Ley drought)
- [ ] Target queries resolve against the map (`Entrance`, `Deepest`, `Location:<tag>`, `FogEdge`); empty resolve discards the roll
- [ ] Scaling hook: dug fraction × core level (can be stub multipliers first)
- [ ] Will ping: what / why / where

## Phase 4 — Delivery variants

- [ ] FusedWarning path (Wandering monster pack stub)
- [ ] ChoiceSlate (Strange relic or Lost traveler) with soft-pause lean
- [ ] Scout party → set next-raid intel flags per [Invaders.md](../Design/Invaders.md)
- [ ] Optional location-aware query against **revealed** locations only (needs [map-plan.md](./map-plan.md) Phase 3)
- [ ] Fog transient spawn (Free mana stone) without creating a Map Size location

## Phase 5 — Playtest tune

- [ ] Frequency placeholders
- [ ] Soft-pause vs hard pause decision → update design doc

---

## Suggested first vertical slice

Random Events Phases **1 → 2 → 3 (two events)**, on top of the map slice in [map-plan.md](./map-plan.md) Phases 1–3 (stratum 1 only). Proves settings, event cadence and one boon/bane before full location art.

## Characters this needs

The pool calls for fifteen **Denizens** — a third `EntityKind` beside Defender
and Invader ([Design/Denizens.md](../Design/Denizens.md)). Tracked separately in
[denizen-characters-plan.md](./denizen-characters-plan.md); this plan owns the
scheduler and event pool, not the characters.

## Non-goals

- Events that stamp new permanent mountain locations (map owns placement)
- Editing Design docs during implementation without explicit permission
