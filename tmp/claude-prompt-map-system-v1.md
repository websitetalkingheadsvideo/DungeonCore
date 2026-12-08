# Claude — implement the Map system in Unreal (plan first, then build)

**Copy everything below the line into Claude as the task brief.**

---

## You are

Planning and then building the **Map system** for **Dungeon Core** (Unreal Engine 5.8, C++ module `DungeonCore`): Map Size, mountain bounds, stratum-aware location stamping and reveal, edge breaches, and the Store **Entrance** module. Do **not** start heavy UE wiring until you have written a plan the user approves.

The Map is **not** Random Events. Locations may later be *targeted* by events, but the map owns placement and the events own timing. Do not touch the event scheduler beyond keeping it compiling.

## Read first (end to end)

| Doc | Why |
| --- | --- |
| `Design/Map.md` | **Authoritative spec.** Map Size table, generation, strata, placement, entrances, fog, open questions |
| `Design/Map/locations.md` | Location concepts (Underground Lake, Vein of Ore, Dark Cathedral, Waterfall entrance, Bandit Camp, Infested Cave) |
| `Design/Dungeon Core Levels.md` | Strata unlock at core level 4 and 7 |
| `Design/General.md` | Grid: 1 block = 10 ft = **300 UU** |
| `Design/New Game.md` | `WBP_NewGame`, Map Size row (documented, may not be built) |
| `Design/Store.md` | Grid architecture (`BP_DungeonGrid`, `TryPlace`, instanced mesh components), **Entrance** row, Map Table, Scrying Lens |
| `Design/Invaders.md` | Entrance pathing, Scout party intel |
| `todo/map-plan.md` | Phased build order (backbone; refine after inventory) |
| `todo/random-events-plan.md` | Only to keep the two plans separate |
| `.cursorrules`, `.cursor/rules/*.mdc` | Project rules (summarized below) |

**Do not edit `Design/*.md`.** Propose doc deltas in the plan and wait for explicit written permission.

## Current state (verified from source; confirm before trusting)

The live C++ tree is **`DungeonCore/Source/DungeonCore/`** (gitignored; search tools that respect `.gitignore` will miss it, use `rg --no-ignore`). The tracked mirror `Source/DungeonCore/` lags and has no `Run/` folder. Edit the live tree only; report the mirror drift, do not sync or commit.

Already in C++:

- `EDungeonMapSize` (`Small`, `Medium`, `Large`), `DungeonRunSettings::GetBoundsSide` (25 / 35 / 49) in `Public/Run/DungeonRunSettings.h`.
- `UDungeonRunSettingsSubsystem` (game instance): `GetMapSize`, `GetMapSizeIndex`, `GetGridSide`, `SetMapSize`, `SetMapSizeFromIndex`, `OnRunSettingsChanged`. Its header says `WBP_NewGame` sets it before spawning `BP_DungeonGrid`, and `BP_DungeonGrid.InitGrid` reads it.
- `FDungeonSnapshot` (`Public/Save/DungeonSnapshot.h`, version 4): `MapSize`, `GridSize`, `CellSize`, `Cells` (0 wall / 1 dug), `Revealed`, `RoomId`, `RevealRadius`, `MapTableCount`.
- `Public/Run/RandomEventSubsystem.h` mentions `BP_DungeonGrid.BreachCells` and `ERandomEventTarget::Breach`.

Blueprint side (**verify through Unreal MCP before planning**): `BP_DungeonGrid` owns the grid (`InitGrid`, `Rebuild`, `TryPlace`, `UpdateMapTableReveal`, `BreachCells`, `bDungeonBuilt`, instanced mesh components). `WBP_NewGame` lives on `L_NewGame`.

Known doc/code mismatches to resolve (report, do not guess):

- `Design/New Game.md` says the Map Size row is **not built**, but the C++ comments say `WBP_NewGame` already writes it. Check the widget.
- `BreachCells` already exists in the grid. Find out what it means today (worker pocket breach vs. mountain-edge breach) and do not conflate the two.
- The grid is a single `GridSize x GridSize` layer today. Strata are a data-model concern for this task, not vertical geometry.

Not existing yet (confirm with a search): run seed, location catalog, stamping, reveal, stratum model, mountain-edge breach, sealed/open entrance state, Store Entrance item.

## Spec summary (full text in `Design/Map.md`)

- **Map Size** Small 25x25 (3 locations, 1 entrance), Medium 35x35 (5, 1-2), Large 49x49 (8, 2-3). Core 3x3 dead-center. Bounds are hard; digging into an edge cell opens a **breach** (raw cave mouth) and never expands bounds.
- **Start Game (stratum 1 only):** carve bounds, place core, store one **run seed**, stamp stratum 1 location footprints into undug stone, reveal on dig contact.
- **Strata:** stratum 2 at core level 4, stratum 3 at core level 7. Generated **on unlock**, never at Start Game, from run seed + stratum index (deterministic, independent of unlock timing and reloads). Deeper strata get `Interior` locations only (entrances are stratum 1 only, assumed).
- **Placement:** no overlap with core or other locations (padding >= 1 block); entrances on the perimeter, >= 8 blocks from core, spread across N/E/S/W; interior >= 5 blocks from core; optional theme filter; locations never auto-connect.
- **Entrance module (Store):** frame + door + lights on a breach; open or missing door lets invaders path in, closed door seals that entrance. Distinct from the interior Door/archway.
- **Fog:** Map Table reveal already exists; do not rebuild it. Only integrate location reveal with it.

Provisional answers to the open questions (put each in **one** constexpr table so the user can change them in one place): location counts are **per run**, spread across strata; entrances and breaches are **stratum 1 only**.

## Architecture guidance

- **Authoritative logic in C++**, exposed to Blueprint only where `BP_DungeonGrid` and `WBP_NewGame` need it. Reuse `UDungeonRunSettingsSubsystem` and `FDungeonSnapshot`; extend them, do not add parallel run-settings or save types.
- **Pure functions** for generation, for example `GenerateStratumLayout(Seed, StratumIndex, MapSize, Catalog) -> FDungeonStratumLayout`, using an `FRandomStream` derived from the run seed and stratum index. No global state, no input mutation. This makes placement unit-testable and reload-safe.
- **Data:** location catalog as a `UDataTable` row struct (`FTableRowBase`) with strongly typed enums for tags (`Entrance`, `Interior`, ...), footprint size, optional theme mask. Counts and distances in constexpr, following the style of `DungeonRunSettings.h`.
- **Events, not Tick:** the grid reports `NotifyCellDug` to the map; the map fires `OnLocationRevealed` and `OnBreachOpened` delegates. Entrance seal state changes fire a delegate that invader pathing reads.
- **Save:** extend `FDungeonSnapshot` (run seed, unlocked strata, stamped locations with id / stratum / origin / revealed, breach and seal state) and bump `DungeonSnapshotVersion`. Mismatched saves are already rejected; keep it that way.
- **Blueprint edits** only through the Unreal MCP. Never edit `.uasset` / `.umap` directly.

## First vertical slice (in order)

1. **Settings:** verify the `MapSize` wiring end to end (`WBP_NewGame` row, `InitGrid` sizing, save/load round-trip). Add the run seed. Smoke: Map Size does not change Randomness.
2. **Bounds + breach:** grid sized from the Map Size table with the core centered; cannot dig past the perimeter; digging an edge-adjacent cell opens a breach flag that invader pathing (or a stub + log) can read.
3. **Locations, stratum 1:** catalog table, stamp at Start Game, reveal on dig contact, fog hides until contact.
4. **Entrance module:** Store item placed on a breach; open vs closed door toggles the path.
5. Later, not in this slice: strata 2 and 3 (generator may exist and be tested, but is not wired until core level unlock exists), location art, location events.

Do not block the slice on Fab imports. Placeholder markers (debug volume or simple library mesh) are fine for revealed locations; call each placeholder out as a gap. Failed asset finds log an `Error`, never a silent cube.

## Project rules to obey

- Modern UE C++, explicit includes, `UPROPERTY` / `UFUNCTION` / `USTRUCT` metadata, strongly typed enums and structs, comments in English only.
- **Strict typing, explicit parameters (no default parameter values), pure functions, explicit errors, no fallbacks.** Existing code has some defaults and an index fallback to Medium; do not copy those patterns into new code.
- **DRY inventory before any new function, event or macro:** list what exists on `BP_DungeonGrid` and the C++ module (via MCP and `rg --no-ignore`) in your plan. If something similar exists, ask the user: reuse, extend or new.
- 1 block = 300 UU. Minimal, focused diffs that preserve the architecture.
- No third-person template content. New content only under the allowed `/Game/` top-level folders.
- **MCP down = report in the first paragraph and stop.** No hand-rolled workarounds.
- PIE blocking your work: stop PIE via MCP and continue, do not ask.
- Any process with no useful response in 5 minutes: kill it and tell the user.
- Do not commit or push; do not suggest git operations.

## Planning deliverable (before heavy coding)

Write **`tmp/map-system-plan-v1.md`**:

1. **Current state:** exact C++ files, `BP_DungeonGrid` functions and variables, `WBP_NewGame` state, what `BreachCells` means today, how dig and reveal flow now.
2. **Inventory (DRY):** bulleted list of existing functions you will reuse or extend, and anything similar you found.
3. **Data model:** enums, structs, DataTable row, snapshot fields, seed derivation, breach/seal state.
4. **Integration map:** dig -> reveal/breach, save/load, invader pathing, Store placement.
5. **Phased tasks** with exact file paths and graph names, refining `todo/map-plan.md`.
6. **Test plan:** PIE steps and logs to check.
7. **Open questions:** only what you cannot infer from the design.
8. **Design doc deltas:** proposed text only.

Then **stop and wait for approval**.

## Acceptance criteria (first slice)

1. New Game selects Map Size; the value persists across Start Game and Load.
2. PIE grid side matches the selected Map Size (25 / 35 / 49); the core is centered; cannot dig past the edge.
3. Digging an edge-adjacent cell opens a breach that invaders can use (stub pathing OK if raids do not exist yet; otherwise flag + log).
4. Stratum 1 shows the expected location count for the size; digging into a footprint reveals it; fog hides it until contact.
5. The same run seed produces the same layout after save/load.
6. An Entrance placed on a breach with a closed door blocks that path; opening it restores the path.
7. Changing Map Size changes nothing about Randomness or the event scheduler.

## Out of scope

- Random Events scheduler, catalog, Will delivery, location events.
- Vertical geometry or dig UI for strata 2 and 3.
- Full location art or whole-pack Fab migrations.
- Final Entrance mana cost, final min distances (placeholders OK; log them).

## Chat deliverables when implementing

1. Files changed, and where the bounds, breach and reveal hooks live.
2. PIE test steps for a Small map: dig to the edge, confirm the breach, confirm one location reveal.
3. Any design contradictions or doc/code mismatches found. Report them; do not silently invent.
