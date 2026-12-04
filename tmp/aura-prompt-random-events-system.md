# Aura — Random Events + Map Size / Locations (plan + implement)

**Copy everything below the line into Aura as the task brief.**

---

## You are

Planning and building **Dungeon Core**’s **Random Events** runtime **and** the related **Map Size / pre-placed locations / dig-to-edge entrances** systems. Do **not** jump into heavy UE wiring until you have a written plan the user can approve.

**Authoritative design (read end-to-end first):**

| Doc | Why |
| --- | --- |
| [Design/Random Events.md](../Design/Random%20Events.md) | Full system outline — settings, rules, systems sketch, Map Size, locations, entrances, event pool |
| [Design/Random Events/checklist.md](../Design/Random%20Events/checklist.md) | Design lock + checklist |
| [todo/random-events-plan.md](../todo/random-events-plan.md) | Phased build order (use as backbone; refine after repo inventory) |
| [Design/New Game.md](../Design/New%20Game.md) | `WBP_NewGame`; Random Events row exists; **Map Size** documented, not built |
| [Design/Random Events/locations.md](../Design/Random%20Events/locations.md) | Scratch location concepts |
| [Design/Random Events/location-asset-candidates.md](../Design/Random%20Events/location-asset-candidates.md) | Fab packs for locations (do not import whole packs blindly) |
| [Design/Store.md](../Design/Store.md) | **Entrance** backlog item (seal mountain breaches) |
| [Design/Invaders.md](../Design/Invaders.md) | Scout party intel hook; entrance pathing |
| [Design/Will.md](../Design/Will.md) | Event announcement / scout warning |
| [Design/General.md](../Design/General.md) | Grid = **300 UU**; doors/thresholds |
| [Design/Theme.md](../Design/Theme.md) | Interior Door/archway ≠ mountain Entrance module |

Layout examples (structure only, **not** a style guide):

- [start-map-two-locations-example-v1.png](<../Design/Reference Images/Random Events/start-map-two-locations-example-v1.png>)
- [built-dungeon-layout-example-v1.jpg](<../Design/Reference Images/Random Events/built-dungeon-layout-example-v1.jpg>)

**Do not edit `Design/*.md`** unless the human explicitly allows it in chat. Propose doc deltas in the plan.

---

## Product goal (three layers — do not merge)

### 1) Map Size (New Game)

- New card row: **Map Size — Small / Medium / Large** (default **Medium**).
- Hard dig **bounds** = side of the mountain (cannot expand past envelope).
- Odd footprints so **3×3 core** is centered:

| Size | Bounds (blocks) | Pre-placed locations | Entrance-tagged |
| --- | --- | ---: | ---: |
| Small | 25×25 | 3 | 1 |
| Medium | 35×35 | 5 | 1–2 |
| Large | 49×49 | 8 | 2–3 |

- Vertical depth stays on **core strata** (`Design/Dungeon Core Levels.md`), not Map Size.

### 2) Locations (world content)

- At **Start Game**, stamp location footprints into **undug** stone inside bounds.
- Player **digs into** them → reveal (meshes + rules). Discovery is dig, not a Random Event roll.
- Tags: `Entrance` (perimeter), `Interior`, etc. Placement rules in Random Events.md (no overlap, min distances, entrance side spread).
- Digging **to** a mountain-edge cell opens a **breach** (raw cave mouth). Invaders can path in. Bounds still do not expand.

### 3) Random Events (timed catalog)

- Existing New Game row: **Random Events — Low / Medium / High** (default Medium) — **frequency only**.
- Scheduler after tutorial: gates (no tutorial, no core defense, one-at-a-time, cooldown, no 3-bane streak, never fatal to core).
- Categories: Boon / Bane / Choice (+ biome tags). Optional location-aware queries against **already revealed** locations or fog **transients** — must **not** stamp permanent mountain locations.
- Scale effects by **dug fraction × core level**, not Map Size alone.
- Will delivers: what / why / where; fused warning for approaching threats; choice slate (lean soft-pause).

### Independent knobs (never conflate)

| Knob | Job |
| --- | --- |
| Random Events | Timed event frequency |
| Randomness | Hero-tier spawn % (`Design/Monsters.md`) |
| Map Size | Mountain bounds + location count |
| Difficulty / Crisis Discipline | Worker interrupt banking, etc. |

---

## Store: Entrance module

- New placeable on a **breach / edge opening**: frame + **door** + lights.
- Cave mouth alone is valid; closed door seals that entrance so the player can build without invader pressure through that hole.
- Distinct from interior **Door/archway** theme thresholds.

---

## Suggested first vertical slice

Ship in this order (matches `todo/random-events-plan.md`):

1. **Run settings** — persist `MapSize`; keep `RandomEventsTier`; New Game Map Size UI.
2. **Mountain bounds + dig-to-edge breach** — pathing flag for open breaches.
3. **Random Events scheduler** — timer + gates + history (empty or stub catalog OK).
4. **Two Instant events** end-to-end (e.g. Ley surge + Ley drought) + Will ping.
5. Then locations stamp/reveal, Entrance store item, fused warning / choice slate, Scout party → Invaders intel.

Do **not** block the slice on Fab pack imports. Placeholder meshes / volumes are fine until Phase content.

---

## Architecture (plan must propose after inventory)

Inventory the repo **first** (C++ + BP). Prefer extending existing run-settings / dig / grid types over parallel systems.

Suggested shape (adjust to what exists):

- Run settings: `RandomEventsTier`, **`MapSize`**, existing theme/family/randomness.
- Map: bounds from Map Size; perimeter mountain; breach cells; location reservation layer.
- `URandomEventSubsystem` (or equivalent): timer, gates, weighted pick, resolver, history.
- `UDataTable` / Primary Data Asset for `EventDef` rows (fields sketched in Random Events.md).
- Location catalog data for footprints/tags; stamp at Start Game; reveal on dig contact.
- Store Entrance item hooks into breach seal state for invader pathing.
- Blueprint: New Game row + Will/choice slate only as needed; **authoritative logic in C++**.

Follow project rules: modern UE C++, explicit includes, delegates over Tick, no silent primitive fallbacks for missing library meshes, **1 block = 300 UU**.

**MCP:** If New Game / Store widgets need Unreal MCP, state that dependency. If MCP is down, **stop and report** — no hand-rolled widget workarounds unless the user opts in.

---

## Planning deliverables (due before heavy coding)

Write **`tmp/random-events-system-aura-plan.md`** containing:

1. **Current state** — what exists for New Game save fields, dig grid, fog, invaders pathing, Will, store placement.
2. **Data model** — enums, save fields, EventDef schema, LocationDef schema, breach/seal state.
3. **UI spec** — Map Size row order on card, tooltips, Will FAQ strings.
4. **Integration map** — dig → reveal/breach; scheduler → resolver → Will; Scout party → Invaders; Entrance → path block.
5. **Phased tasks** — refine [todo/random-events-plan.md](../todo/random-events-plan.md) with **exact file paths** after inventory.
6. **Open questions** — only what you cannot infer from design.
7. **Design doc deltas** — propose only; do not edit `Design/` until approved.
8. **“Implement after approval”** checklist.

Then wait for user approval before implementing.

---

## Out of scope

- Merging Randomness (Hero rolls) or Difficulty into Random Events / Map Size.
- Events that create new permanent mountain locations.
- Full location art pass / whole-pack Fab migrates (content phase later).
- Tuning final frequency minutes or Store Entrance mana cost (placeholders OK; log them).
- Reputation/danger meter coupling to event severity (explicitly out of v1).
- Editing `.uasset` / `.umap` outside approved Unreal MCP / project workflow.

---

## Acceptance criteria (first slice)

1. New Game can select Map Size; value persists on Start Game / Load.
2. PIE dig grid matches selected bounds; cannot dig past mountain edge.
3. Digging an edge cell creates an open breach invaders can use (stub pathing OK if raids exist; else flag + log).
4. With Random Events Medium, after tutorial, scheduler becomes eligible; blocked during tutorial and during a stub “core defense” gate.
5. Force-fire (debug) resolves Ley surge and Ley drought with Will-visible feedback (log minimum if Will UI incomplete).
6. Changing Map Size does not change Random Events tier or Randomness.
7. No new permanent location stamped by an event resolver.

---

## Engineering constraints

- Minimal, focused diffs; reuse existing systems after inventory (DRY).
- Failed asset finds: **log Error**, no silent cube fallback for “real” content paths.
- Comments in English only.
- Prefer strongly typed enums/structs for tiers, categories, location tags.

---

## Chat deliverables when implementing

1. Which files changed and where the scheduler / bounds / breach hooks live.
2. PIE test steps for Map Size Small + force Random Event.
3. Any design contradictions found — report, do not silently invent.
