# Random Events + Map Size / Locations — implementation plan

> Design source of truth: [Design/Random Events.md](../Design/Random%20Events.md). Short checklist: [Design/Random Events/checklist.md](../Design/Random%20Events/checklist.md).

**Goal:** Ship run settings (Map Size; event frequency rides the existing **Randomness** setting), mountain-bound map with pre-placed locations and dig-to-edge entrances, then a gated Random Events scheduler with Will delivery.

**Architecture:** Map gen stamps location footprints and bounds at Start Game. Dig reveals locations and can open edge breaches. Random Events is a separate timer/catalog/resolver that never places mountain locations. Store Entrance module seals breaches.

**Tech stack:** Unreal Engine 5, Dungeon Core C++ (authoritative), Blueprint UI (`WBP_NewGame`), Will telemetry.

**Global constraints:**

- 1 gameplay block = 10 ft = **300 UU**
- **Randomness is one knob**: event roll frequency + Hero spawn rate. Do not split them, and do not merge either into Map Size or Difficulty
- No `.uasset` / `.umap` edits by agent tooling that bypasses project workflow
- Prefer delegates over Tick for event scheduling

---

## Phase 0 — Docs / settings surface

- [ ] Add **Map Size** row copy to [Design/New Game.md](../Design/New%20Game.md) (if not already mirrored)
- [ ] Add **Entrance module** backlog row to [Design/Store.md](../Design/Store.md)
- [ ] Confirm Will FAQ lines for Map Size + Random Events

## Phase 1 — Run settings

- [ ] Extend run/save settings struct with `MapSize` (`Small|Medium|Large`, default Medium) beside existing `Randomness`
- [ ] Retire `RandomEventsTier` — the scheduler reads `Randomness`; migrate any saves that already wrote it
- [ ] Wire `WBP_NewGame` Map Size panel (same interaction pattern as Random Events)
- [ ] Persist on Start Game; verify Load round-trip
- [ ] Smoke: changing Map Size does not change Randomness
- [ ] Smoke: raising Randomness raises **both** Hero spawn rate and event roll rate

## Phase 2 — Mountain bounds + dig-to-edge

- [ ] Allocate dig grid from Map Size table (25² / 35² / 49²), core 3×3 centered
- [ ] Mark perimeter as mountain exterior (no dig past)
- [ ] Digging an **edge-adjacent** cell from inside opens a **breach** (raw cave entrance), does not expand bounds
- [ ] Invader pathing can use open breaches; closed/sealed cannot
- [ ] PIE: Small map, dig to edge, confirm breach; confirm cannot dig beyond

## Phase 3 — Location stamp + reveal

- [ ] Location catalog data (start from [locations.md](../Design/Random%20Events/locations.md)): id, footprint, tags (`Entrance`/`Interior`/…), optional biome mask
- [ ] At Start Game: place N locations per Map Size; enforce no overlap, min distances, entrance perimeter + side spread
- [ ] Dig contact → reveal location (activate meshes/rules)
- [ ] PIE: Medium map shows expected count; dig into pocket reveals; fog hides until contact

## Phase 4 — Store Entrance module

- [ ] Store item: Entrance (frame + door + lights); place only on breach / edge opening
- [ ] Open door / no module = invaders can enter; closed door = sealed for that entrance
- [ ] Distinguish from interior Door/archway theme shells
- [ ] PIE: seal breach, confirm raids stop using that path; reopen and confirm path returns

## Phase 5 — Random Events scheduler (empty catalog OK)

- [ ] `RandomEventScheduler` (or equivalent subsystem/component): timer from Low/Med/High placeholders
- [ ] Gates: tutorial, core defense, active event, cooldown
- [ ] History buffer for streak rule
- [ ] Debug cheat: force fire next / force category
- [ ] PIE: Medium tier fires only after tutorial; blocked during defense

## Phase 6 — Catalog + resolver (first-pass pool)

- [ ] Data assets / table for EventDefs from [Random Events.md](../Design/Random%20Events.md) pool
- [ ] Weighted pick with biome mask + `bOncePerRun` + streak
- [ ] Resolver applies one Instant boon and one Instant bane end-to-end (e.g. Ley surge / Ley drought)
- [ ] Scaling hook: dug fraction × core level (can be stub multipliers first)
- [ ] Will ping: what / why / where

## Phase 7 — Delivery variants

- [ ] FusedWarning path (Wandering monster pack stub)
- [ ] ChoiceSlate (Strange relic or Lost traveler) with soft-pause lean
- [ ] Scout party → set next-raid intel flags per [Invaders.md](../Design/Invaders.md)
- [ ] Optional location-aware query against **revealed** locations only
- [ ] Fog transient spawn (Free mana stone) without creating a Map Size location

## Phase 8 — Content / assets

- [ ] Prioritize Tier A packs in [location-asset-candidates.md](../Design/Random%20Events/location-asset-candidates.md) (Cave Camp entrance, Crystal Cave vein, etc.)
- [ ] Migrate only needed meshes; verify Auto Exposure / HDRI notes from that doc
- [ ] Scale-check to 300 UU grid

## Phase 9 — Playtest tune

- [ ] Frequency placeholders
- [ ] Min distances on Small (must fit 3 locations + 1 entrance)
- [ ] Soft-pause vs hard pause decision → update design doc
- [ ] Fog tell decision → update design doc

---

## Suggested first vertical slice

Phases **1 → 2 → 5 → 6 (two events)** before full location art. Proves settings, mountain edge, and event cadence without blocking on Fab imports.

## Characters this needs

The pool calls for fifteen **Denizens** — a third `EntityKind` beside Defender
and Invader ([Design/Denizens.md](../Design/Denizens.md)). Tracked separately in
[denizen-characters-plan.md](./denizen-characters-plan.md); this plan owns the
scheduler, map and locations, not the characters.

## Non-goals

- Events that stamp new permanent mountain locations
- Editing Design docs during implementation without explicit permission
