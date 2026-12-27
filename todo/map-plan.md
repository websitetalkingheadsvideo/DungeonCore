# Map — implementation plan

> Design source of truth: [Design/Map.md](../Design/Map.md). Location concepts: [Design/Map/locations.md](../Design/Map/locations.md).
> Verified current state, the `InitGrid` DSL trace, mirror drift and proposed doc deltas:
> [tmp/map-system-plan-v1.md](../tmp/map-system-plan-v1.md) (review artifact, 6 Dec 2026).
> **Phases below were rewritten 6 Dec 2026 against the live editor via Unreal MCP.** Several
> items previously listed as "to verify" or "to build" are already shipped and are ticked here.

**Goal:** Ship the Map Size setting, a mountain-bounded dig grid with the core centered, stratum 1
location stamping and reveal, breaches and the Entrance module, then deeper strata on core level unlock.

**Architecture:** Start Game stores a run seed, carves bounds, places the core and stamps stratum 1
footprints. Dig reveals locations and can open edge breaches. Strata 2 and 3 generate from the seed
when core level 4 and 7 unlock. The map does not read Randomness or the event scheduler.

**Tech stack:** Unreal Engine 5, Dungeon Core C++ (authoritative), Blueprint UI (`WBP_NewGame`), save/load.

**Global constraints:**

- 1 gameplay block = 10 ft = **300 UU** per [Design/General.md](../Design/General.md). The build's
  `BP_DungeonGrid.CellSize` default is **200**; **decided 6 Dec 2026: the build moves to 300**, docs stand
- Map Size is independent of **Randomness** and Difficulty
- No `.uasset` / `.umap` edits by agent tooling that bypasses project workflow
- Prefer delegates over Tick for reveal and breach events
- **MCP graph hazard:** `write_graph_dsl` appends a fresh copy of a function and re-points the entry,
  orphaning the old body ([Design/Store.md](../Design/Store.md) — `TryPlace` once had nine stranded
  copies). End every graph edit by deleting unreachable nodes and recompiling

---

## Verified state (6 Dec 2026)

Already built and correct:

- `EDungeonMapSize`, `DungeonRunSettings::GetBoundsSide` (25 / 35 / 49), `UDungeonRunSettingsSubsystem`
  (`GetMapSize`, `GetGridSide`, `SetMapSize`, `SetMapSizeFromIndex`, `OnRunSettingsChanged`)
- `FDungeonSnapshot` v4 carries `MapSize`, `GridSize`, `CellSize`, `Cells`, `Revealed`, `RoomId`,
  `RevealRadius`, `MapTableCount`
- `WBP_NewGame` Map Size row: `Btn_MapSize` + `Btn_MapSize_0..2`, `MapSizeIndex`, and `StartDungeon`
  calls `SetMapSizeFromIndex` **before** spawning `BP_DungeonGrid`
- `TryDig` enforces hard bounds (`1 .. GridSize-2`), so the outer ring is already the mountain shell
- `TryDig` detects an edge-adjacent dig, adds the cell to `BP_DungeonGrid.BreachCells` and prints
  `breach opened at X=.. Y=..`. **`BreachCells` means mountain-edge breach**, not worker pocket
- `ApplySnapshot` restores Map Size correctly: `SetMapSize(snapshot.MapSize)` then
  `SetGridSize(snapshot.GridSize)`

- `InitGrid` sizes `Cells` / `Revealed` from the new side and stamps the 3x3 core at the matching
  centre. A defect reported here on 6 Dec was **withdrawn the same day**: the DSL print-out looks
  sequential, but the `bind` lines are pure nodes evaluated at their point of use, which is after
  `SetGridSize`. Verified by node inspection; see the review artifact, section 1.3. Still to be
  confirmed in PIE

Not built: run seed, location catalog, stamping, footprint reveal, stratum model, breach seal state,
Entrance store item.

Not available to build against: raid AI and invader pathing are unimplemented
([Design/Invaders.md](../Design/Invaders.md)), so breach and seal consumers are flag + log + stub.

---

## Phase 0 — Docs / settings surface

- [ ] `Design/Map.md` **Build status** is stale (says the `MapSize` setting and dig bounds are unbuilt)
- [ ] `Design/New Game.md` says the **Map Size**, **Randomness** and **Difficulty** rows are not built;
      all three are on the card
- [ ] `Design/Map.md` **Strata** table and **Generation** section go to **four** strata: stratum 4 at
      core level 10, per [Dungeon Core Levels.md](../Design/Dungeon%20Core%20Levels.md). No doc change
      needed for cell size — the build moves to 300 UU instead
- [ ] `Design/Map.md` **Map Size** table: entrance-tagged counts are pinned to 1 / 1 / 2 for v1, so the
      1-2 and 2-3 ranges read as the eventual target, not the shipped value
- [ ] `Design/Store.md` **Entrance** row: note it needs its own placement predicate
- [ ] `Design/Map.md` **Fog of war**: the docs describe reveal depth only. Add how fog is presented
      (soft masked plane, Phase 2b) and record that the old per-cell random jitter was removed
- [ ] Confirm Will FAQ lines for Map Size

Proposed replacement text is in the review artifact, section 8. **Design docs need explicit written
permission before editing** ([design-docs-write-permission](../.cursor/rules/design-docs-write-permission.mdc)).

## Phase 1 — Run settings and seed

- [x] `EDungeonMapSize`, `UDungeonRunSettingsSubsystem` (`GetGridSide`) and `FDungeonSnapshot.MapSize`
      exist in C++ (3 Dec 2026)
- [x] `WBP_NewGame` Map Size panel wired; `StartDungeon` writes it to the subsystem before the spawn
- [x] Load restores Map Size (`ApplySnapshot` → `SetMapSize` → `SetGridSize`)
- [x] `InitGrid` sizes the grid from `GetGridSide` and centres the core correctly (verified by node
      inspection 6 Dec; PIE confirmation is the first test below)
- [x] Add `RunSeed` to `UDungeonRunSettingsSubsystem` — `GetRunSeed` (logs an `Error` if unset),
      `HasRunSeed`, `RollRunSeed` (GUID-derived, non-negative, returns the seed), `SetRunSeed`.
      Written 6 Dec in `Public/Run/DungeonRunSettingsSubsystem.h` /
      `Private/Run/DungeonRunSettingsSubsystem.cpp`. **Internal only** — nothing on the card
- [x] Roll the seed in `WBP_NewGame:StartDungeon` (6 Dec): exec chain is now
      `Cast → SetMapSizeFromIndex → RollRunSeed → SpawnActor`, with the subsystem on its self pin.
      Done with `create_node` / `break_pins` / `connect_pins`, not `write_graph_dsl`, so no orphaned
      function copy was left behind
- [x] Add `RunSeed` to `FDungeonSnapshot` and bump `DungeonSnapshotVersion` 4 → 5 (6 Dec).
      **Invalidates every existing save slot** — version-4 saves are rejected on load
- [x] Full module rebuild done 6 Dec (`Build.bat DungeonCoreEditor Win64 Development`, 70s, exit 0),
      editor closed and relaunched. The MCP session had to be re-initialized afterwards — the editor's
      log showed `Unknown session id ... client should reinitialize` until the tool list was refreshed
- [x] `BP_DungeonGrid:CaptureSnapshot` — `GetDungeonRunSettingsSubsystem → GetRunSeed` into the
      MakeStruct's `RunSeed` pin (input 12). The `Version` pin picked up 5 from the struct default on
      its own, so it needed no edit
- [x] `BP_DungeonGrid:ApplySnapshot` — `SetRunSeed` inserted between `SetMapSize` and `SetGridSize`,
      fed from the BreakStruct's `RunSeed` (output 12; note every field after it shifted by one, so
      `MapTableCount` moved 32 → 33). Both Blueprints compiled and saved clean
- [ ] **Cell size 200 → 300 UU.** Change the `BP_DungeonGrid.CellSize` default, then re-check
      everything that reads it: `Rebuild` instance transforms and scales (`CellSize / 100`),
      `CellCenter`, `CellAtScreen`, `PlaceLampAt` wall offsets, `BuildInteriorGeometry`,
      `BuildFocusCeiling`, camera `CamDist` / zoom targets, and `TryPlace` model Z. Placed models were
      imported to fit a 200 UU square ([Design/Store.md](../Design/Store.md)), so expect them to read
      small until re-scaled — log each one rather than silently scaling
- [ ] PIE: Small / Medium / Large give side 25 / 35 / 49, `Cells.Num()` 625 / 1225 / 2401,
      `CoreCell` 312 / 612 / 1200, core dead-centre, no out-of-bounds in `Rebuild`
- [ ] PIE: at 300 UU a 3x3 core chamber measures 900 x 900 UU, and Small / Medium / Large come to
      7500 / 10500 / 14700 UU square, matching the World (UU) column in
      [Design/Map.md](../Design/Map.md)
- [ ] Smoke: changing Map Size does not change Randomness or the event cadence

## Phase 2 — Mountain bounds and dig-to-edge

- [x] Dig grid allocated from the Map Size table (25² / 35² / 49²), core 3x3 centred
- [x] Perimeter ring is mountain exterior; `TryDig` refuses it with "That tile is outside the dig grid"
- [x] Digging an edge-adjacent cell records a breach in `BreachCells` and does not expand bounds
- [x] Breach follows the rounded mountain (22 Dec 2026): a dug cell whose outward neighbour is
      `Mountain` is a breach. `Rebuild` calls `RefreshBreaches`; the old outer-ring check in `TryDig`
      could never fire once the mountain covered that ring
- [x] Raw cave mouth: `BuildMountainEdge` builds the edge as one block per cell under two rocks, and
      leaves the cells outside a breach open; `AddMouthRocks` lines both sides of the opening. Test: `tmp/test-cave-mouth.py`
- [ ] Replace the breach `PrintString` with a `LogDungeonMap` line plus an `OnBreachOpened` delegate
- [x] Seal state (23 Dec 2026): `IsBreachOpen(Cell)`. No `BreachSealed` array: an Entrance's `ItemYaw` is
      0-3 closed and 4-7 open, so saves carry it with no new field. `BreachCells` is untouched
- [ ] Stub consumer that logs each open breach, standing in for invader pathing
- [ ] Confirm `ERandomEventTarget::Breach` still resolves after the change
- [ ] PIE: Small map, dig to the edge, confirm one breach and one delegate fire

## Phase 2b — Fog presentation (soft edge)

**Mountain in the fog (22-23 Dec 2026).** The player must not be able to see where the mountain ends
before digging near it. Mountain squares start hidden and show only within reveal range of something dug.
`M_DungeonFog` works from world position, so `SetupRockFog` lays the same fog, fully opaque, over `RockISM`
and `MountainISM` as an overlay material. The fog sheet is four times the map's width and never clears
outside the mountain. In the mask, red drives the sheet and green the rocks; `MountainDeep` squares never
get red. `RefogMountain` fixes older saves on load. Test: `tmp/test-rock-fog.py`.

Added 6 Dec after a PIE review: the fog reads as a wall of cubes, and the frontier is uneven in a
way that moves. Two separate causes.

**Rendering.** `Rebuild` adds one opaque cube instance to the `Fog` instanced-mesh component for
every hidden cell, at `Z = CellSize * 0.725`, scaled `CellSize / 100` wide and 1.45 tall. Hard square
edges by construction. It also clears and re-adds every instance on every dig — up to 2401 of them on
a Large map, per dig.

**Shape.** `RevealAround` does not test a clean radius. It rolls
`RandomFloatInRange(0, 1.25 * RevealRadius)` **per cell, per call**, so at radius 2 the threshold
lands anywhere in 4..6.5: distance² 4 always passes, distance² 5 passes ~60% of the time, distance² 8
never does. `Revealed` is only ever set true and `RevealAround` runs again on every dig, so cells that
failed a roll can pass later — the frontier creeps outward and ground dug near repeatedly ends up
wider than a fresh tunnel. `UpdateMapTableReveal` re-rolls the entire frontier at once when the radius
changes.

Neither the jitter nor the cube presentation appears in [Design/Map.md](../Design/Map.md) or
[Design/Store.md](../Design/Store.md), which describe only "clear for 2 squares, 4 with two tables".

**Target:** `Revealed[]` stays the single gameplay truth — what is visible, and what intel and pathing
read. The softness is presentation only and never decides anything.

- [x] Remove the jitter from `RevealAround` (6 Dec): the test is now `dx² + dy² <= RevealRadius²`.
      Ends the creeping edge and the per-dig re-roll. While in there, a **stranded orphan copy of the
      whole function body** was found and deleted — 28 unreachable nodes with hardcoded radius-2
      constants, left by an earlier `write_graph_dsl` edit. 33 nodes removed in total, 43 remain
- [ ] Watch for this: the clean disc at radius 2 reveals 13 cells, where the jitter averaged ~21.
      If the fog now sits too close, widen to `dx² + dy² <= RevealRadius² + RevealRadius` (21 cells at
      radius 2) rather than reintroducing randomness
- [x] Fog mask: a `GridSize x GridSize` **RTF_R8 render target** created in `SetupFog` (7 Dec),
      stored in the new `FogRT` variable. Built in Blueprint via `CreateRenderTarget2D` rather than
      C++, so no rebuild was needed — it is presentation, not gameplay state
- [x] `UpdateFogMask()` Blueprint function (7 Dec): canvas-draws a 1x1 white tile per revealed cell
      into the render target. Called from `InitGrid`, `TryDig`, `ApplySnapshot` and
      `UpdateMapTableReveal` — never per frame
- [x] Bilinear filtering on the render target does the cell-boundary gradient (default for RTs)
- [x] `/Game/Materials/M_DungeonFog` (7 Dec): unlit, translucent, two-sided. UVs are offset by a
      panning sample of `Good64x64TilingNoiseHighFreq` (`DistortAmount` 0.06) before sampling
      `FogMask`, then `1-mask` through a `SmoothStep` (`EdgeLow` 0.35, `EdgeHigh` 0.80) drives opacity;
      `FogColor` drives emissive. All five are parameters, tunable on an instance without a recompile
- [x] The existing `Fog` instanced component is **repurposed** rather than replaced: `SetupFog` swaps
      its mesh to `/Engine/BasicShapes/Plane`, creates a dynamic material instance from `M_DungeonFog`,
      and adds **one** instance scaled to `GridSize * CellSize` at `Z = CellSize * 0.75`. `Rebuild` no
      longer clears the fog component or adds per-cell fog cubes (11 nodes removed, 79 → 68)
- [ ] Check it against the ceiling and roam systems (`RevealCeiling`, `BuildFocusCeiling`,
      `EnterRoam`) — a translucent plane over the grid may fight them
- [ ] **Likely first bug:** mask texel (x, y) may not line up with the plane's UVs, so the fog can read
      mirrored or rotated 90°. Fix in the material by flipping or swizzling the TexCoord, not by
      changing the draw loop
- [ ] PIE: dig a corridor; the boundary is a gradient, and it does **not** move when you dig elsewhere.
      Reveal depth is still 2 cells, and 4 with two Map Tables

Unlocks two things already on this plan: the **Scrying Lens** becomes a local ring written into the
same mask, and the **fog tell** for unrevealed footprints (decision 8) becomes a faint value in the
mask rather than a system of its own.

Open choices: blur in the material (tunable without a rebuild — leaning this way) or on the CPU when
writing the mask; fog colour per theme or neutral. Risk: if one texel per cell reads too coarse,
supersample 2x or 4x per cell.

## Phase 3 — Location stamp, reveal and strata

Built 23 Dec 2026, stratum 1 only. Differs from the first draft of this phase in three ways: places live in
their own `Locations` list instead of a `Cells` code of 3 (every reader of `Cells` takes non-zero as open floor);
the catalog is a C++ table, not a DataTable, until rewards exist; the snapshot version did not change, so saves
from before still load, with no places in them.

- [x] `Public/Map/DungeonMapSettings.h` (catalog, counts, distances), `DungeonMapTypes.h`, `DungeonMapLibrary`
      (`GenerateLocations`, `OpenTouchedLocations`, `GetLocationCells`)
- [x] Counts 3 / 5 / 8 with 1 / 1 / 2 waterfalls. **Placeholder sizes:** Vein of Ore 2x2, Dark Cathedral 3x5
- [x] `RollLocations` in `InitGrid`; `OpenLocations` at the top of `Rebuild` catches every way of digging, opens
      the whole footprint and shows "FOUND: ..."
- [x] `DressPlaces` and one `Dress...` function per place furnish them from the owned packs (approved art, matches `L_ItemsGallery` 61-66; Vein of Ore uses the blue mana stone look, `BlueCrystal`)
- [x] Saved in `FDungeonSnapshot.Locations`. `dc.locations` lists them; `dc.debug.grid` draws hidden ones orange
- [x] Tests: `tmp/test-location-layouts.py` (900 rolls), `tmp/test-locations.py`; `tmp/show-places.py` for a look
- [x] Waterfall is a real fall: rocks and a recolored stream mesh (`WetFalls`), pool water in `WetPool`
- [x] **Lake clearing** (24 Dec 2026): workers standing in a lake clear it, at most 2 counting. 20 minutes of work in total
      (one worker 20, two 10), kept if they leave and saved in `FDungeonLocation.WorkDone` / `bCleared`. Rules in
      `DungeonMapLibrary` (`AdvanceClearing`), numbers in `DungeonMapSettings.h`; `WorkPlaces` runs it each tick,
      `UpdateWorkLabels` shows progress, `SendWorker` leaves working workers alone. A cleared place loses its art and is
      a plain room. No XP yet: the game has none. Test: `tmp/test-lake-clearing.py`
- [x] **Vein of Ore** (numbers from Andy, 24 Dec 2026). Built, tested and approved. Up to 2 workers mine it, 1 mana
      a second each, and it never runs out. Finding it raises the worker limit from 3 to 5 (`WorkerLimit`). The dig
      discount still stops at 3 workers. No XP yet: the game has none
- [x] **Bandit Camp** (numbers from Andy, 24 Dec 2026). Built, tested and approved. One worker loots it in 1 minute for
      one free Loot Bait (`FreeLootBaits`, saved), then it becomes a plain room. The bandits' return waits for combat
      Tests for both: `tmp/test-vein-camp.py`, `tmp/test-label-squares.py`. Numbers: `DungeonMapSettings.h`
- [x] Store items inside a found place (Andy, 24 Dec 2026): it must be **cleared** first, the player must **control** it, and
      nothing goes on what the place is about (crystals, altar, eggs). `CheckPlaceRules` sets `PlaceReason`, used by
      `CanPlaceAt` and `PlaceEntrance`. Control = one of your monsters stands inside. Taken squares are read from the
      `DressParts` bounds, so moving art moves them. Lakes, camp and infested cave stay locked until their job is
      done, and so does the cathedral until it is cleansed; the vein and waterfall have nothing to clear. A cleared
      place counts as controlled, so it needs no monster in it. When a drop is refused, Will says why (`WillSay` on
      `WBP_DungeonHUD`, `tmp/test-will-says.py`). Test: `tmp/test-place-rules.py`
- [x] **Gollum** on the island lake. Built, tested and approved 24 Dec 2026. `ADungeonSneaker`
      (`Source/DungeonCore/*/Denizen`), driven by `HuntPlaces` on `BP_DungeonGrid`; animations in
      `/Game/Denizen/Golumn/Motion`. Rests 60 s once the island is found, then kills a worker or minion that has no
      other monster within 2 squares, runs home and rests 3 minutes. Clearing the lake drives him off. Saved with
      the dungeon. Test: `tmp/test-gollum.py`
      ([location-events.md](../Design/Random%20Events/location-events.md))
  - [x] **Sneak:** hidden until he strikes. 5% chance to be noticed each time he comes within 2 squares of a monster
        (he shows for 4 s and runs home), 2% chance per square of a split-second glimpse. The numbers were
        approved by Andy; they are properties on `ADungeonSneaker`
  - [ ] Nothing can fight or kill him until combat exists
- [ ] **Workers at work** (Andy, 26 Dec 2026). Built and tested 26 Dec, waiting for Andy to see it. Workers with a job in a lake,
      cave, camp, vein or cathedral step up to the nearest rock wall and swing at it, and at the floor a third of the
      time; only as many as count toward the job. Who works and where: `GetWorkSides`, `ShowWork` in
      `DungeonWorkerLibrary`, called by `ShowWorkers` on `BP_DungeonGrid`. Clips `<model>_MineWall` and `_MineFloor` come
      from `tmp/make-worker-swings.py`, set by `tmp/set-worker-swings.py`. The spider has no tool and only fidgets.
      Test: `tmp/test-worker-swings.py`
- [x] **Dark Cathedral ghosts** (rules from Andy, 25 Dec 2026). Built, tested and approved 26 Dec. Three ghosts
      wake 2 minutes after it is found and drift about the cathedral only. 20 minutes of work, at most 2 workers
      counting, cleanses it; until then nothing can be placed there. The scenery stays afterward and the empty squares
      take items. The ghosts harm nobody until combat exists. Rules: `AdvanceHaunting`, `ShowsScenery`; ghosts:
      `ADungeonHaunt`, driven by `HauntPlaces` on `BP_DungeonGrid`. The choir and consecrated ground
      ([location-events.md](../Design/Random%20Events/location-events.md)) are not built. Test: `tmp/test-ghosts.py`
- [x] **Infested Cave** (numbers from Andy, 24 Dec 2026). Built, tested and approved 25 Dec. 20 minutes of work, at most
      2 workers counting. After 2 minutes of work with no guard an egg hatches and kills one worker; any minion or
      stronger standing in the cave holds that clock (`AdvanceHatching`). Clearing gives the plain room. The other
      egg events ([location-events.md](../Design/Random%20Events/location-events.md)) are not built. Test: `tmp/test-infested-cave.py`
- [ ] **Rat Nest** (rules from Andy, 27 Dec 2026). Built and tested 27 Dec, waiting for Andy to see it. A hidden 3x3 place. 60 s after
      it is found, and every 3 minutes, its rats run for the nearest Mana or Monster Generator, chew it for 10 s and stop it (no mana,
      no monster menu). A worker beside it mends it in 30 s. A minion or stronger within 2 squares of a generator keeps the rats off it.
      Clearing is 20 minutes of work, at most 2 workers counting (Andy has not picked this one). Rats: `ADungeonRats`, driven by `RatPlaces`
      on `BP_DungeonGrid`; scenery: `DressRatNest`; numbers: `DungeonMapSettings.h`; saved in `FDungeonLocation.RatRest` / `Chewed`.
      Route-finding is shared with Gollum in `DungeonGridPath`. Show map: `L_RatNest`. Test: `tmp/test-rat-nest.py`, look: `tmp/show-rat-nest.py`
- [ ] **Fog tell:** built and tested 25 Dec 2026, look approved by Andy. A soft paler patch in the fog beside a hidden
      place, on the side facing the dungeon, the same for every place. Shows from 8 squares away and grows clearer
      (`GetFogHints`, `HintRange` in `DungeonMapSettings.h`). Drawn in the blue channel of the fog mask by
      `UpdateFogMask`; color is `HintColor` in `M_DungeonFog`. Test: `tmp/test-fog-hints.py`
  - [ ] Fixed 25 Dec 2026, waiting for Andy to see it: once clear ground reaches the place, the patch moves to the fog right beside it, so it shows until the place is found. Before, nothing showed for the last square or two
- [ ] Core level 4 unlocks stratum 2, level 7 stratum 3, **level 10 stratum 4**, `Interior` locations
      only. Generator written and tested but **not wired** until core levels exist
- [x] PIE: Medium shows the expected count; digging into a footprint reveals it; fog hid it until contact

## Phase 4 — Store Entrance module

- [x] **Entrance** store row (22 Dec 2026): item index 17, `StoreItem_17` in Support & Intel, model
      `Props/StoreItems/Staging/Entrance`. 100 mana, own icon (23 Dec 2026)
- [x] Placement: `CanPlaceAt` allows it only on a `BreachCells` square, tunnels included, and refuses it
      everywhere else. `PlaceEntrance` handles the buy
- [x] Fit: `RebuildEntrances` draws it one cell wide and tall on the line between the dungeon floor and the
      mountain, as two frames back to back because the model's back is bare. They are plain mesh components,
      not instances (the model's glTF material can't be instanced), rebuilt from `Placed`, so saves need
      nothing extra. Test: `tmp/test-entrance.py`
- [x] Door (23 Dec 2026): click an Entrance to swing it open or closed (`ClickEntrance`, `ToggleEntranceAt`,
      `HangEntranceDoors`, `SwingEntranceDoors`). New ones start closed. The model is now a frame (`Entrance`)
      and a door (`Entrance_Door`), split in Blender by `tmp/build-entrance-door.py`. Tests:
      `tmp/test-entrance-door.py`, `tmp/click-entrance.py`, `tmp/watch-door-swing.py`
- [x] Lanterns (23 Dec 2026): the glass is its own slot on `Entrance` using the wall lamp's `M_LanternWall`, and
      `HangEntranceDoors` puts a point light at each of the four lanterns.
      `TintEntranceLamps` gives them a softer version of the theme's lamp color. Test: `tmp/test-entrance-themes.py`
- [x] **Your own monsters walk through it** (Andy, 24 Dec 2026, approved 25 Dec): it only blocks the side that touches the outside, open or
      closed. Every other item is walked around, and a monster with no way through stays put with a NO WAY THROUGH alert
      instead of walking in place (`BfsVisit`, `NextStep`, `OrderMove`, `AutoMove`). Test: `tmp/test-walk-past-items.py`
- [ ] Invaders use `IsBreachOpen`: open door / no module = they can enter; closed door = sealed
- [ ] Distinguish from the interior Door / archway theme shells
- [ ] PIE: seal a breach, confirm the stub reports the path closed; reopen and confirm it returns

## Phase 5 — Location content and art

- [ ] Prioritize Tier A packs in
      [location-asset-candidates.md](../Design/Random%20Events/location-asset-candidates.md):
      Cave Camp (camp + waterfall), Alien Cave Biome, Abandoned Temple, Crystal Cave vein
- [ ] Wall-embedded ore vein variant from `Environments/Crystal_Cave`
- [ ] Migrate only needed meshes; verify Auto Exposure / HDRI notes from that doc
- [ ] Scale-check against the settled cell size

## Phase 6 — Playtest tune

- [ ] Min distances on Small (must fit 3 locations + 1 entrance)
- [ ] Tune the fog hint's look and strength, and the fog blur radius and noise scale; record the
      final form in the design doc
- [x] Entrance mana cost: 100 (23 Dec 2026)
- [ ] Lift the pinned entrance counts to the designed 1-2 / 2-3 ranges, rolled from the run seed

---

## Decisions (6 Dec 2026)

| # | Question | Decision |
| --- | --- | --- |
| 1 | Cell size 200 vs 300 UU | **300 UU.** The build changes; `General.md`, `.cursorrules` and the Map.md World (UU) column stand |
| 2 | Breach seal shape | **Parallel `BreachSealed` bool array.** `BreachCells` and the Random Events `Breach` target are untouched |
| 3 | Snapshot scope this slice | **Run seed, unlocked strata and stamped locations only.** `Cells` stays one layer; per-stratum cells are a later bump |
| 4 | Strata count | **4.** Stratum 4 at core level 10, per `Dungeon Core Levels.md`; `Map.md` gets the correction |
| 5 | Footprint sizes and rewards | **Placeholders proposed here**, each logged as a placeholder and listed for review |
| 6 | Entrance counts | **Pinned low for v1:** Small 1, Medium 1, Large 2. Ranges return in Phase 6 |
| 7 | Run seed visibility | **Internal only.** Rolled at Start Game, saved, never shown |
| 8 | Fog tell for an unrevealed footprint | **A subtle hint** in the rock face, placeholder art until Phase 5 |

Taken as settled by [Design/Map.md](../Design/Map.md): location counts are **per run**, spread across
strata; entrances and breaches are **stratum 1 only**.

## Non-goals

- Random Events scheduling, catalog or Will delivery ([random-events-plan.md](./random-events-plan.md))
- Vertical geometry or dig UI for strata 2 and 3
- Full location art or whole-pack Fab migrations
- Editing Design docs during implementation without explicit permission
