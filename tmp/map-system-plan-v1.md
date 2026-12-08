# Map system — implementation plan v1

> Written 2026-12-06 from a live Unreal MCP session plus `rg --no-ignore` over the live tree.
> Design source of truth: [Design/Map.md](../Design/Map.md), [Design/Map/locations.md](../Design/Map/locations.md).
> Refines [todo/map-plan.md](../todo/map-plan.md). **No code written yet — awaiting approval.**

## 0. Headline findings (read these first)

1. **`InitGrid` is correct. A defect reported here on 6 Dec was withdrawn the same day.**
   The DSL print-out reads as if `GridSize` is captured before the new side is written, but those
   `bind` lines are pure nodes, not assignments, and pure nodes are evaluated when the impure node
   consuming them executes. Every read happens after `SetGridSize`. See
   [1.3](#13-initgrid-checked-and-cleared).
2. **Mountain-edge breaches already exist and already work.** `TryDig` adds the cell to
   `BreachCells` and prints `breach opened at X=.. Y=..`. `BreachCells` means
   *mountain-edge breach*, not worker pocket — so there is nothing to disambiguate and
   nothing to split. See [1.4](#14-trydig-bounds-and-breach).
3. **Hard bounds already work.** `TryDig` rejects anything outside `1 .. GridSize-2`, so the
   outer ring is already the mountain shell.
4. **`Design/New Game.md` is stale.** The card has `Btn_MapSize` + `Btn_MapSize_0..2`,
   `WBP_NewGame.MapSizeIndex`, and `StartDungeon` writes it to the subsystem before the grid
   spawns. The doc says "Not built" for Map Size, Randomness **and** Difficulty; all three are built.
5. **`CellSize` is 200 UU, not 300.** The grid's default is `200`. `Design/General.md` and
   `.cursorrules` both say 300. Every world-size figure in `Design/Map.md` assumes 300.
6. **The tracked mirror is not a lagging copy — it is a different generation.** `Source/DungeonCore/`
   shares only `DungeonCore.cpp`, `Public/DungeonCore.h` and `Character/*` with the live tree.
7. **Strata may be four, not three.** `Design/Dungeon Core Levels.md` grants max depth **4** at
   core level 10. `Design/Map.md` and the brief describe three.

---

## 1. Current state (verified)

### 1.1 C++ (live tree `DungeonCore/Source/DungeonCore/`)

| File | What it gives the map |
| --- | --- |
| `Public/Run/DungeonRunSettings.h` | `EDungeonMapSize {Small, Medium, Large}`; `constexpr GetBoundsSide()` → 25 / 35 / 49, with a `default:` fallback to Medium |
| `Public/Run/DungeonRunSettingsSubsystem.h` | `GetMapSize`, `GetMapSizeIndex`, `GetGridSide`, `SetMapSize`, `SetMapSizeFromIndex`, `OnRunSettingsChanged`; `MapSize` is `Transient`, default `Medium` |
| `Public/Save/DungeonSnapshot.h` | `DungeonSnapshotVersion = 4`; `MapSize`, `GridSize`, `CellSize`, `Cells`, `Revealed`, `RoomId`, `RevealRadius`, `MapTableCount` |
| `Public/Save/DungeonSaveSubsystem.h` | `SaveToSlot` / `LoadFromSlot` / `DoesSlotExist` / `DeleteSlot`, 3 slots, instance-group capture/restore |
| `Public/Run/RandomEventSubsystem.h` | `ERandomEventTarget::Breach` — "the most recent cell added to `BreachCells`" |

No run seed, no location catalog, no stamping, no stratum model, no seal state anywhere in C++.

### 1.2 Blueprint (read live through MCP)

- `BP_DungeonGrid` (`/Game/Monsters/Core/`): **104 functions**, **112 variables**.
  Relevant: `InitGrid`, `Rebuild`, `TryDig`, `TryPlace`, `CanPlaceAt`, `RevealAround`,
  `UpdateMapTableReveal`, `DetectRooms`, `CaptureSnapshot`, `ApplySnapshot`,
  `SendWorkersToDig`, `BFS` / `NextStep` / `BfsVisit`, `RemoveLampsAt`, `RotateItemTo`.
  Relevant variables: `GridSize`, `CellSize`, `Cells`, `Revealed`, `RoomId`, `CoreCell`,
  `bDungeonBuilt`, `RevealRadius`, `MapTableCount`, `LastDug`, `Events`, **`BreachCells`**.
- Defaults on the CDO: `GridSize = 31`, `CellSize = 200`, `RevealRadius = 2`,
  `CoreCell = 480`, `BreachCells = []`.
- Cell codes: `0` wall, `1` dug, **`2` core** (the snapshot comment only documents 0 and 1).
- Implemented events: `ReceiveBeginPlay`, `ReceiveTick`, `OnRandomEventFired`,
  `FinishRoamExit`, `LockOverviewView`, `ReceiveActorBeginOverlap`.
- `WBP_NewGame` (`/Game/UI/`): variables `ThemeIndex`, `MonsterIndex`, `RandomIndex`,
  `DifficultyIndex`, **`MapSizeIndex`**; functions `RefreshSelection`, `ApplyScene`,
  `ApplyDressing`, `StartDungeon`. Widget tree has `Btn_MapSize`, `Btn_MapSize_0..2`.

### 1.3 `InitGrid` — checked and cleared

Read back as DSL. **The `bind` lines are not assignments** — they are pure-node outputs, flattened by
the DSL printer to the top of the function. A pure `VariableGet` has no exec pin and is evaluated
wherever its value is consumed, so the order below is a printing artifact, not an execution order:

```
bind _gridsize   = GetGridSize()            ; <-- 31 (the CDO default), read BEFORE the write
bind _centre     = (_gridsize - 1) / 2      ; <-- 15, from the stale value
if (not bDungeonBuilt):
    SetbDungeonBuilt(true)
    SetGridSize( GetGridSide(RunSettingsSubsystem) )   ; now 25 / 35 / 49
    SetCoreCell( (GetGridSize()/2) * GetGridSize() + GetGridSize()/2 )  ; NEW side — correct
    Array.Clear(Cells); Array.Clear(Revealed)
    Array.Resize(Cells,    _gridsize * _gridsize)      ; 961 — STALE
    Array.Resize(Revealed, _gridsize * _gridsize)      ; 961 — STALE
    for dy in -1..1: for dx in -1..1:
        Cells[(_centre + dy) * _gridsize + (_centre + dx)] = 2   ; STALE centre and stride
        RevealAround(_centre + dx, _centre + dy)
    Rebuild()
```

Verified by node inspection, not by reading the DSL:

- `Resize(Cells, GridSize * GridSize)` takes its Size from `Math|Integer|int*int`, whose A and B both
  come from one `K2Node_VariableGet` of `GridSize` (`K2Node_VariableGet_39`). That node has **no input
  pins and no exec pin** — it is pure, and it is not a local or a `K2Node_TemporaryVariable`.
- Exec chain inside the `if`: `SetbDungeonBuilt` → **`SetGridSize`** → `SetCoreCell` → `Clear(Cells)`
  → `Clear(Revealed)` → `Resize(Cells)` → `Resize(Revealed)` → the 3x3 stamp loops → `Rebuild`.
  Both resizes and both loops execute after the write, so they read the new side.
- `(GridSize - 1) / 2` and `GridSize / 2` agree for every odd side, so the stamp centre and `CoreCell`
  match.

So Map Size works end to end today: card → `SetMapSizeFromIndex` → `GetGridSide` → correctly sized
arrays → centred core. `ApplySnapshot` takes the same path on load
(`SetMapSize` → `SetGridSize`). **Still worth confirming in PIE** — tests 1 and 2 in
[section 6](#6-test-plan) do exactly that; the expected values there are unchanged.

**What went wrong in the first reading:** the DSL's `bind _gridsize (GetGridSize)` was read as a
snapshot taken at that line. It is not. Any future DSL review of this project should treat `bind` as
"a pure node exists", and check exec order separately with `get_connected_subgraph` or `get_node_infos`.

### 1.4 `TryDig` — bounds and breach

```
if (X >= 1 and X < GridSize-1 and Y >= 1 and Y < GridSize-1):          ; hard bounds, already in
  if (Revealed[i] and Cells[i] == 0):                                   ; must be revealed wall
    if (any 4-neighbour != 0):                                          ; must touch open floor
      if (Mana >= DigCost * (1 - 0.25 * min(WorkerCount,3))):
        Mana -= cost
        Cells[i] = 1
        if (X == 1 or X == GridSize-2 or Y == 1 or Y == GridSize-2):     ; EDGE-ADJACENT
            BreachCells.Add(i)
            PrintString("breach opened at X=.. Y=.. cell=..")           ; <-- only consumer today
        RemoveLampsAt(i); RevealAround(X,Y); Rebuild(); PlaceLamp(X,Y)
        LastDug = i; SendWorkersToDig()
      else: HUD alert "NOT ENOUGH MANA TO DIG"
    else: "Dig from a tile next to open floor"
  else: "Dig revealed floor only - expand from the edge"
else: "That tile is outside the dig grid"
```

So: bounds enforced, breach detected, breach recorded, nothing reads it but `PrintString` and
the Random Events `Breach` target. No seal state, no delegate, no invader hook.

### 1.5 `StartDungeon` (WBP_NewGame) — exec chain

`Entry → GetGameInstanceSubsystem(DungeonRunSettingsSubsystem) → Cast → SetMapSizeFromIndex(MapSizeIndex)
→ SpawnActor BP_DungeonGrid at (50000, 0, 0) → ApplyTheme(ThemeIndex) → SetFamily(MonsterIndex)
→ SetRandomness(RandomIndex) → SetDifficulty(DifficultyIndex) → RemoveFromParent`

Map Size reaches the subsystem **before** the grid spawns, exactly as the C++ header claims.

### 1.6 Invader pathing

`Design/Invaders.md` status line: raid AI, spawn tables and runtime character sheets are **not**
implemented. C++ has `InvaderPartyStateComponent` and the character-sheet subsystem only.
Acceptance criteria 3 and 6 can therefore only be met as **flag + log + stub**, which the brief allows.

### 1.7 Mirror drift (report only, do not sync)

Shared between live and tracked: `DungeonCore.cpp`, `Public/DungeonCore.h`, `Private/Character/*`,
`Public/Character/*`. Live-only: all of `Run/`, `Save/`, `Settings/`, `Data/DungeonAssetRow.h`,
`UI/*`, `DungeonCoreGameModeBase`. Tracked-only (older generation, gone from live):
`Sim/DungeonSimSubsystem`, `Sim/Grid/DungeonGridState`, `World/DungeonChunkActor`,
`World/DungeonBuildCursorActor`, `Player/DungeonCameraPawn`, `Player/DungeonPlayerController`,
`Game/DungeonGameMode`, `Data/Dungeon*Row.h`, `Save/DungeonRunSaveGame.h`, `UI/DungeonHudWidget`,
`UI/DungeonRunSetupWidget`.

---

## 2. Inventory (DRY) — reuse before adding

**Reuse as-is, do not duplicate:**

| Existing | Use for |
| --- | --- |
| `UDungeonRunSettingsSubsystem` | Map Size; **extend** with the run seed |
| `DungeonRunSettings::GetBoundsSide` | grid side |
| `FDungeonSnapshot` | **extend**; do not add a second save struct |
| `UDungeonSaveSubsystem` | slots, version rejection — untouched |
| `BP_DungeonGrid.BreachCells` | mountain-edge breach cells — **already correct semantics** |
| `TryDig` bounds test | hard bounds — already correct |
| `TryDig` edge test | breach detection — already correct |
| `Revealed` + `RevealAround` + `UpdateMapTableReveal` + `RevealRadius` | fog; location reveal integrates, does not replace |
| `Cells` codes 0/1/2 | add `3 = reserved location footprint` rather than a parallel array |
| `DetectRooms` / `RoomId` | room detection for cleared locations |
| `TryPlace` / `CanPlaceAt` | store placement — **needs a new rule** for the Entrance (see 4.4) |
| `CaptureSnapshot` / `ApplySnapshot` | save round-trip; extend both |
| `BFS` / `NextStep` | future invader pathing over breaches |

**Similar things found — flagging rather than guessing:**

- `BreachCells` is already read by `ERandomEventTarget::Breach`. Adding seal state to the same
  list changes what that target means. Question in [7](#7-open-questions).
- `Events` (BP variable) and `OnRandomEventFired` already exist; the map must not touch them.
- `RevealRadius` is global fog depth. Location reveal is per-footprint and must not write it.

**Genuinely new:** run seed, location catalog, stratum model, stamping, footprint reveal,
seal state, Entrance store item.

---

## 3. Data model

### 3.1 One constexpr table

New `Public/Map/DungeonMapSettings.h`, same style as `DungeonRunSettings.h`, **no default
parameter values, no fallback case** (the existing `default: return 35` is not copied):

```cpp
namespace DungeonMapSettings
{
    constexpr int32 MaxStrata            = 4;   // stratum 4 at core level 10
    constexpr int32 EntranceStratum      = 1;   // entrances and breaches are stratum 1 only
    constexpr int32 MinPaddingBlocks     = 1;
    constexpr int32 MinCoreDistEntrance  = 8;
    constexpr int32 MinCoreDistInterior  = 5;

    // Per RUN, spread across strata. Stratum 1 keeps every entrance.
    constexpr int32 GetLocationCount(const EDungeonMapSize Size);   // 3 / 5 / 8
    constexpr int32 GetEntranceCount(const EDungeonMapSize Size);   // 1 / 1 / 2, pinned low for v1
}
```

### 3.2 Enums and structs — `Public/Map/DungeonMapTypes.h`

```cpp
UENUM(BlueprintType) enum class EDungeonLocationTag : uint8
{ Entrance, Interior, Resource, Hazard };

UENUM(BlueprintType) enum class EDungeonLocationState : uint8
{ Hidden, Revealed, Abandoned, Occupied, Cleared };

USTRUCT(BlueprintType) struct FDungeonLocationRow : public FTableRowBase
{
    FName   LocationId;
    FText   DisplayName;
    TArray<EDungeonLocationTag> Tags;   // strongly typed, not an FName mask
    FIntPoint FootprintBlocks;          // e.g. 3x3, Waterfall 2x1
    int32   ThemeMask;                  // 0 = any theme
    TSoftObjectPtr<UStaticMesh> MarkerMesh;   // may be unset -> debug volume + Warning
};

USTRUCT(BlueprintType) struct FDungeonStampedLocation
{
    FName LocationId;
    int32 StratumIndex;
    int32 OriginCell;                   // top-left cell, grid-local
    FIntPoint FootprintBlocks;
    EDungeonLocationState State;
};

USTRUCT(BlueprintType) struct FDungeonStratumLayout
{
    int32 StratumIndex;
    TArray<FDungeonStampedLocation> Locations;
};
```

Catalog asset: `/Game/Data/DT_MapLocations` (row struct above), seeded from
[Design/Map/locations.md](../Design/Map/locations.md). Missing or unloadable logs an `Error`,
never a silent empty catalog — same contract `URandomEventSubsystem::LoadCatalog` already keeps.

### 3.3 Seed derivation

- `int32 RunSeed` added to `UDungeonRunSettingsSubsystem` (run-wide, same lifetime as Map Size)
  and to `FDungeonSnapshot`.
- `FRandomStream StratumStream(HashCombine(static_cast<uint32>(RunSeed), static_cast<uint32>(StratumIndex)))`.
- Generation depends only on `(RunSeed, StratumIndex, MapSize, Catalog)`, so unlock timing and
  reloads cannot change a layout.

### 3.4 Pure generator

`Public/Map/DungeonMapLibrary.h`, a `UBlueprintFunctionLibrary`, all statics, no state:

```cpp
static void GenerateStratumLayout(
    const int32 RunSeed,
    const int32 StratumIndex,
    const EDungeonMapSize MapSize,
    const TArray<FDungeonLocationRow>& Catalog,
    FDungeonStratumLayout& OutLayout);

static bool CanStampFootprint(/* grid side, cells, core cell, existing stamps, origin, footprint, tag */);
static bool IsEdgeAdjacentCell(const int32 Cell, const int32 GridSide);
static int32 PerimeterSideOfCell(const int32 Cell, const int32 GridSide);  // 0..3 = N/E/S/W
```

Unit-testable through the existing `AutomationTestToolset`.

### 3.5 Snapshot additions (version 4 → 5)

```cpp
int32 RunSeed = 0;
int32 UnlockedStrata = 1;
TArray<FDungeonStampedLocation> StampedLocations;   // every stratum, every state
TArray<int32>  BreachCells;                         // mirrors the BP array
TArray<bool>   BreachSealed;                        // parallel, same length
```

`Cells` stays a single `GridSize * GridSize` layer for this slice (see open question 2).

---

## 4. Integration map

### 4.1 Dig → reveal / breach

`TryDig` keeps its bounds and edge tests. After `Cells[i] = 1` it calls one new C++ entry point
instead of growing the Blueprint:

`UDungeonMapLibrary::NotifyCellDug(Grid, Cell)` → resolves footprint hit and edge hit, then the
grid broadcasts `OnLocationRevealed(LocationId, OriginCell)` and `OnBreachOpened(Cell)`.
The `PrintString` becomes a `LogDungeonMap` `Log` line plus the delegate. Events, not Tick.

### 4.2 Fog

Reveal only flips `Revealed` for the footprint's own cells and swaps the marker in. Nothing
touches `RevealRadius` or `UpdateMapTableReveal`. Unrevealed footprints look like plain rock
(fog tell is an open question).

### 4.3 Save / load

`CaptureSnapshot` writes the new fields; `ApplySnapshot` restores them in the block that already
runs `SetMapSize` → `SetGridSize`. Bump `DungeonSnapshotVersion` to 5; mismatched saves keep
being rejected.

### 4.4 Store placement — the Entrance conflict

`TryPlace` today refuses anything that is not an empty square of a room of at least 2x2, never a
corridor, a single dug square or the core. A breach is an edge-adjacent dug cell, usually the end
of a tunnel — so **the Entrance module cannot be placed under the current rule**. It needs a
per-item placement predicate: `RequiresBreachCell` for the Entrance, the existing room rule for
everything else. This is a change to a shared function, so it is called out rather than assumed.

Also note the MCP hazard recorded in [Design/Store.md](../Design/Store.md): `write_graph_dsl`
**appends** a fresh copy of a function and re-points the entry, orphaning the old body.
`TryPlace` once carried nine stranded copies. Every graph edit in this plan ends with deleting
unreachable nodes and recompiling.

### 4.5 Invader pathing

Open breaches publish through `OnBreachOpened` / seal state. With no raid AI yet, the consumer is
a stub that logs. No pathing is written in this slice.

---

## 5. Phased tasks

### Phase 1 — Settings and seed (no new systems)

- [ ] **Fix `InitGrid`**: write `SetGridSize(GetGridSide())` first, then read `GridSize` for the
      local side, centre, resize and core stamp. File: `BP_DungeonGrid:InitGrid` via MCP.
- [ ] Add `RunSeed` to `UDungeonRunSettingsSubsystem` (`Public/Run/DungeonRunSettingsSubsystem.h`
      / `Private/Run/DungeonRunSettingsSubsystem.cpp`): `GetRunSeed`, `SetRunSeed`, `RollRunSeed`.
- [ ] `WBP_NewGame:StartDungeon` — roll the seed next to `SetMapSizeFromIndex`, before the spawn.
- [ ] Add `RunSeed` to `FDungeonSnapshot`, bump version to 5; wire `CaptureSnapshot` /
      `ApplySnapshot`.
- [ ] Decide `CellSize` 200 vs 300 before any world-space work (open question 5).

### Phase 2 — Bounds and breach (mostly hardening)

- [ ] Replace the breach `PrintString` with `LogDungeonMap` + `OnBreachOpened`.
- [ ] Add seal state (`BreachSealed` or a struct — open question 1) and `IsBreachOpen(Cell)`.
- [ ] Stub consumer that logs every open breach on a timer-free delegate.
- [ ] Confirm nothing regressed for `ERandomEventTarget::Breach`.

### Phase 3 — Locations, stratum 1

- [ ] `Public/Map/DungeonMapSettings.h`, `DungeonMapTypes.h`, `DungeonMapLibrary.h` + `.cpp`.
- [ ] `/Game/Data/DT_MapLocations` with the six concepts from `locations.md`.
- [ ] `GenerateStratumLayout` + constraint helpers; automation tests for Small (3 locations +
      1 entrance must fit) through Large.
- [ ] Stamp at Start Game: `Cells[footprint] = 3`.
- [ ] `NotifyCellDug` → footprint hit → `OnLocationRevealed` → marker swap.
- [ ] Snapshot `StampedLocations`; reload reproduces the layout.

### Phase 4 — Entrance module

- [ ] Store row 15 (`Entrance`), icon, cost placeholder, logged as a placeholder.
- [ ] Per-item placement predicate in `TryPlace` / `CanPlaceAt`.
- [ ] Door open / closed toggles the breach's seal state through the delegate.

### Phase 5 — Deferred (not this slice)

Strata 2 and 3 generation wired to core level, location art, location events, real Entrance cost,
tuned min distances.

---

## 6. Test plan

| # | Steps | Expected | Log to watch |
| --- | --- | --- | --- |
| 1 | New Game → Map Size **Small** → Start | `GridSize == 25`, `Cells.Num() == 625`, `CoreCell == 312`, core 3x3 dead-centre | `LogDungeonMap` init line |
| 2 | Same for **Medium** / **Large** | 35 / 1225 / 612 and 49 / 2401 / 1200; **no array-out-of-bounds** in `Rebuild` | `LogBlueprintUserMessages` must stay clean |
| 3 | Dig toward any wall until the dig is refused | "That tile is outside the dig grid" at the perimeter ring | status message |
| 4 | Dig the last legal cell on an edge | breach recorded once; `OnBreachOpened` fires once | `LogDungeonMap` breach line |
| 5 | Dig into a stamped footprint | location reveals; marker appears; fog hid it until contact | `OnLocationRevealed` |
| 6 | Save → quit → Load | same `RunSeed`, same `StampedLocations`, same breach + seal state | version-5 load accepted |
| 7 | Place Entrance on a breach, close the door | seal state flips; stub logs path closed; reopen restores | stub log |
| 8 | Change Map Size across three new runs | event cadence identical; `RandomnessIndex` untouched | `LogDungeonEvents` interval |

## 7. Open questions — **all answered 6 Dec 2026**

> Decisions and their consequences now live in
> [todo/map-plan.md](../todo/map-plan.md#decisions-6-dec-2026). In short: cell size goes to **300 UU**;
> seal state is a **parallel `BreachSealed` array**; the snapshot gains **seed, strata and locations
> only**; `MaxStrata` is **4**; footprint sizes and rewards are **placeholders**; entrance counts are
> **pinned to 1 / 1 / 2**; the run seed is **internal only**; an unrevealed footprint gets **a subtle
> hint**. The original wording is kept below as the record of what was asked.

1. **Breach seal shape.** `BreachCells` already means mountain-edge breach and is read by
   `ERandomEventTarget::Breach`. Add a parallel `BreachSealed` bool array (cheap, keeps the
   existing target working), or replace both with a `TArray<FDungeonBreach>` in C++ and have the
   Blueprint write through it (cleaner, touches an existing BP variable and the event target)?
2. **Snapshot scope.** Keep `Cells` single-layer for this slice, or restructure for per-stratum
   cells now so there is only one version bump?
3. **Run seed visibility.** Internal only, or an enterable seed field on the New Game card?
4. **Footprint sizes.** `locations.md` gives 3x3 for most and 2x1 for the Waterfall entrance, but
   no rewards and no sizes for Vein of Ore or Dark Cathedral. Placeholders proposed by me, or set
   by you before the catalog is written?
5. **`CellSize` 200 vs 300.** The build uses 200; `General.md` and `.cursorrules` say 300; the
   world-UU column in `Map.md` assumes 300. Change the default to 300 (every placed model and
   camera distance shifts), or amend the docs to 200?
6. **Strata count.** `Dungeon Core Levels.md` grants max depth 4 at core level 10. Is
   `MaxStrata` 3 (Map.md) or 4 (Levels.md)?
7. **Entrance count ranges.** Medium 1-2, Large 2-3: roll inside the range from the seed, or pin
   to the low end for v1 determinism?
8. **Fog tell** for an unrevealed footprint: plain rock, or a hint?

## 8. Design doc deltas (proposed text only — no edits made)

1. **`Design/Map.md` → Build status.** Replace "Nothing built: `MapSize` setting, `WBP_NewGame`
   row, dig bounds, breach …" with: *Built — `MapSize` setting (`EDungeonMapSize`,
   `UDungeonRunSettingsSubsystem`, `FDungeonSnapshot.MapSize`), the `WBP_NewGame` Map Size row,
   hard dig bounds in `TryDig`, and mountain-edge breach recording into `BP_DungeonGrid.BreachCells`.
   Not built — run seed, location catalog, stamping, reveal, strata, seal state, Entrance module.
   Known defect: `InitGrid` sizes the grid from a stale `GridSize`.*
2. **`Design/New Game.md` → Map Size.** Drop "**Not built** on the card yet"; the row is
   `Btn_MapSize_0..2` writing `MapSizeIndex` into the subsystem in `StartDungeon`. The same
   correction applies to the **Randomness** and **Crisis Discipline/Difficulty** rows
   (`Btn_Randomness_0..2`, `Btn_Difficulty_0..2` are present).
3. **`Design/General.md` → Grid and scale**, or **`Design/Map.md` → Map Size table.** Reconcile
   300 UU against the build's 200 UU `CellSize`, and restate the World (UU) column to match
   whichever wins.
4. **`Design/Map.md` → Strata**, or **`Dungeon Core Levels.md`.** Reconcile three strata against
   max depth 4 at level 10.
5. **`Design/Map/locations.md`.** Add a footprint and reward column per concept once question 4
   is settled.
6. **`Design/Store.md` → Entrance row.** Note that the Entrance needs its own placement
   predicate because `TryPlace` currently allows room squares only.
