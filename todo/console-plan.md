# Dungeon Core — Developer Console Plan

Plan written 2026-12-21. Covers an in-game console and the first eleven commands.
Revised the same day after auditing which systems are actually live — see §2.


## Status (2026-12-22)

| Command | State |
|---|---|
| `dc.ping` | Done, tested in PIE |
| `dc.mana [amount]` | Done, tested; clamps to 0..MaxMana |
| `fog_clear` / `dc.fog.clear` | Done, tested; state and fog mask both change |
| `fog_reset` / `dc.fog.reset` | Done, tested; restores exactly the fog the dug cells should leave (better than the section 4 note, which assumed it couldn't) |
| `dc.manaregen [rate]` | Done, tested |
| `dc.dig [x y] [radius]` | Done, tested; free, never cuts mountain |
| `dc.place <item> [x y]` | Done, tested; free, real placement rules still apply |
| `dc.monster <family tier> [x y]` | Done, tested; free, open floor only |
| `dc.theme [name or 0-3]` | Done, tested; lamps are rebuilt in the new theme, not stacked |
| `dc.ff`, `dc.pause` | Done, tested |
| `dc.slots`, `dc.load <0-2>` | Done, tested; load now says so when a save is refused |
| `dc.save <0-2>` | Wired, NOT tested: all three slots held real saves |
| `dc.clear [items\|monsters\|all] [level \| x y] [radius]` | Done, tested; built on the new `RemoveItemAt`, `RemoveMonsterAt` and `RefreshItemLabels` grid functions |
| `dc.debug.grid [0\|1]` | Done, tested |
| UMG console | Not started |

Found while testing:
- Fixed: `RemoveLampsAt` recalculated its index after shrinking `LampWall`, so it
  removed the wrong `LampCX/CY/DX/DY` rows. Saves made before 2026-12-22 can hold
  wrong lamp positions.
- Fixed: loading never rebuilt `Mountain` or `CoreCell`, so a loaded map kept the
  shape of the map that was running. `ApplySnapshot` now calls `RestoreMapShape`
  before `SetupFog`. Test: `tmp/check-loads.py`.
- Fixed: that first fix left the old map's mountain and rock meshes behind on every
  load, because `EnsureMountainISM` / `EnsureRockISM` always added new ones. They now
  reuse what is there. Test: `tmp/check-mountain.py`.
- Slot 0 (saved 2026-12-04) has two dug squares inside its mountain, (1,12) and
  (2,12). `TryDig` refuses mountain now, so this is old save data, not a load bug.
- Fixed: `CaptureSnapshot` and `ApplySnapshot` left out `Stairs` and
  `DragLattices`, so their meshes were not saved. Both are now last in each list,
  which keeps older saves lined up; those log a harmless "13 group(s) for 15
  component(s)". A new item mesh must be added to the end of both lists.

- The interface is C++ (`IDungeonDebugTarget`), not a `BPI_DungeonDebug` asset.
- Adding a command: add the function to the interface and a handler to
  `UDungeonDebugSubsystem`, close Unreal, run `tmp/build-dungeoncore.bat`,
  reopen, fill in the graph on `BP_DungeonGrid`.
- In graph DSL, call this Blueprint's own rebuild as `(CallFunction|Rebuild)`.
  `(Calibration|Rebuild)` is what the reader prints, but writing it picks a
  camera-calibration class instead.
- Tests: `tmp/test-dc-mana.py`, `tmp/test-fog.py`, `tmp/test-grid-rebuild.py`,
  `tmp/test-commands.py`, `tmp/test-remove.py`, `tmp/test-clear.py`,
  `tmp/test-overlay.py`, `tmp/test-snapshot-items.py`, `tmp/check-loads.py`,
  run through `tmp/ue-run-python.py`.

---

## 1. How other games do it

Three patterns in use, and they decide everything downstream.

**Quake / Source lineage (CS, Half-Life, most shooters).** One registry of
*commands* and *cvars*, a text box, `find <term>` to search it, `echo`, and
`exec <file>` to replay a script of commands. Valve's split is worth copying:
a **command** is a verb, a **cvar** is a named value you set. Both live in one
table so autocomplete and help come free.

**Unreal's own.** The `~` console is already in the engine, with autocomplete
and help text for anything registered with the Console Manager. Commands come
from three places:
- `IConsoleManager` registration (`FAutoConsoleCommandWithWorldAndArgs`) — gets
  autocomplete, help text, `DumpConsoleCommands`, and a dotted namespace like
  the engine's own `r.*` / `au.*` / `ai.debug.*`.
- `UFUNCTION(exec)` on PlayerController / Pawn / HUD / GameMode / CheatManager —
  trivial to write, but **no autocomplete**, and UE5 dropped UE4's
  `OverrideNativeName` so you cannot give them dotted names without a plugin.
- `ce <EventName>` fires a custom event in the Level Blueprint. Zero code, no
  arguments, useful as a stopgap.

Epic's docs say plainly: prefer the Console Manager over the old Exec interface,
register during init so autocomplete works, and flag development-only entries
`ECVF_Cheat`.

**Management / sim games (RimWorld, Timberborn, Stellaris, Manor Lords).** The
interesting part is *which* commands they ship, and it is the same short list
every time: add resources, force an event or raid, spawn a unit, toggle god
mode, change time scale, and a debug overlay. RimWorld's "Development Mode" is
a toolbar rather than a text box — a reminder that the registry matters more
than the widget, and a palette of buttons can be bolted on later.

**The shipping-build trap.** Unreal strips its `~` console from Shipping, and
`Test` configuration needs a source-built engine. Community consensus: if you
ever want console access in a packaged build, drive it through **your own UMG
widget** that forwards the typed string to `Exec`. The commands survive; only
Epic's input box goes away.

---

## 2. What is actually live (audited 2026-12-21)

Read out of the `.uasset` and `.umap` files, not assumed. This rewrote half the
command list, so it goes before the architecture.

**There are two Source trees, and only one is compiled.** The uproject is
`DungeonCore/DungeonCore.uproject`, so UBT builds **`DungeonCore/Source/DungeonCore/`**
and nothing else — confirmed by `tmp/build-dungeoncore.bat`. The root
`E:\Dungeon Core\Source\` (53 files) is outside the project and is **never
compiled**. An earlier revision of this plan was written against that stale
tree; treat any claim about "the C++ track" from before 2026-12-21 as suspect.

**Stale tree — not built, not referenced:** `UDungeonSimSubsystem`,
`UDungeonGridState`, `ADungeonPlayerController`, `ADungeonChunkActor`,
`UDungeonContentSubsystem`, `UDungeonHudWidget`, `UDungeonRunSetupWidget`. No
Blueprint mentions any of them; `BP_DungeonGrid`, `BP_DungeonCore`,
`BP_DungeonRoamer`, `BP_NewGameMode`, `WBP_DungeonHUD` and `WBP_NewGame` have
stock parents (`Engine.Actor`, `Engine.GameModeBase`, `UMG.UserWidget`), and
`L_NewGame` overrides the `DungeonGameMode` in `DefaultEngine.ini` with
`BP_NewGameMode`. So mana living in Blueprint is not a one-off — for *that*
tree it is the whole story. Tracked in `TODO.md`.

**Live module — built and wired:** `DungeonSaveSubsystem` (+ `DungeonSnapshot`),
`DungeonTimeSubsystem`, `DungeonDifficultySubsystem`, `DungeonRunSettingsSubsystem`,
`RandomEventSubsystem`, `DungeonSettingsSubsystem`, `CharacterSheetSubsystem` /
`CharacterSheetLibrary`, the legacy store widgets, `SkeletalMeshRepairLibrary`.
Two Blueprints already call into it: `BP_DungeonGrid` → `DungeonSaveSubsystem`,
and `BP_GalleryPawn` → `CharacterSheetLibrary::ToggleGalleryInspectSheet`.

**That is the important part for this plan.** C++ builds cleanly here and
Blueprint already calls it, so the console's C++ registry is not new ground —
it follows a path this project has walked twice.

One correction to the first draft of this plan: it assumed F5/F9 save and load
were already bound, from `ADungeonPlayerController::SetupInputComponent`. That
controller is not in use, so those bindings are not live either — and neither
are the WASD pan or the 1–4 build-mode keys. Save deserves a console command
after all (see #8).

**Live in `BP_DungeonGrid`** (the real game):

| Area | Names found |
|---|---|
| Economy | `Mana`, `ManaRegen`, `ManaGens`, `ManaReservoirs` |
| Digging | `Dig`, `DigCost`, `DigCostBase`, `DigCount` |
| Placement | `CanPlaceAt`, `TryPlace`, `ItemNames`, `ItemCosts`, `ItemGroups`, `RotateItemTo`, `ItemYaw`, `ItemInst`, `ItemLabels` |
| Monsters | `BuyMonster`, `SpawnMonster`, `MoveMonster`, `TickMonsters`, `FindMonsterAt`, `FindMonsterNear`, `SelectMonster`, `MonsterNames`, `MonsterMeshes`, `MonsterCell`, `MonsterTarget`, `MonsterMoving`, `Hp`, `HpC` |
| Grid | `InitGrid`, `GridSize`, `CellSize`, `Cells`, `CoreCell`, `BreachCells`, `CellAtScreen`, `CellCenter`, `ApplyFocusCell`, `GetGridSide` |
| Pathing | `BfsQueue`, `BfsVisit`, `BfsHead`, `BestCell`, `BestDistSq`, `FindSpawnCell` |
| Theme | `ApplyTheme`, `TintOne`, `EmissiveTint` |
| Save | `CaptureSnapshot`, `ApplySnapshot`, `SaveToSlot`, `LoadFromSlot`, `RestoreMonsters` |

**Not live anywhere:**
- **Waves.** No `Wave`, `Round` or `Raid` in any Blueprint. The C++ has
  `StartNextWave` / `ScheduleNextWave` / `CurrentWaveNumber`, but nothing calls
  into it. `Invaders` exists as a single Blueprint name with no spawn loop
  behind it, though `BreachCells` and `FindSpawnCell` are in place for one.
- **Core health.** `BP_DungeonCore` is nearly empty — no health, no damage.
  `Hp` / `HpC` sit beside the monster arrays in `BP_DungeonGrid`, so they are
  almost certainly per-monster, not the core.
- **Combat.** No attack, damage, death or kill names on either side.

**Resolved:** the `DungeonSaveSubsystem` reference flagged in an earlier
revision is not dangling. The class is real, at
`DungeonCore/Source/DungeonCore/Public/Save/DungeonSaveSubsystem.h`; the earlier
audit only searched the stale root `Source/`.

---

## 3. Architecture

```
 WBP_DevConsole  (UMG, F10 / backtick)  ──┐
                                          ├──>  "dc.mana 500"  ──>  Exec
 Unreal's native ~ console  ──────────────┘                           │
                                                                      v
                                          IConsoleManager  (dc.* namespace)
                                                                      │
                                                     UDungeonDebugSubsystem
                                                                      │
                                                     BPI_DungeonDebug  │
                                                                      v
                                                            BP_DungeonGrid
```

**One registry, two front ends.** Register every command once with
`IConsoleManager`. Unreal's `~` console picks them up for free, with
autocomplete, in editor and PIE. The UMG widget is a second front end that
forwards its text to the same place, so the console still works in a packaged
build. Do not write the commands twice.

**Namespace everything `dc.`** so typing `dc.` lists the whole set — same trick
as `r.` and `au.`. Nothing else in the engine owns that prefix.

**One target, not two.** Given §2, there is no reason for the console to talk to
the C++ sim subsystem. Every command resolves `BP_DungeonGrid` and calls into it
through a `BPI_DungeonDebug` Blueprint Interface. The C++ side is a thin
dispatcher: parse arguments, find the actor, call the interface, print the
result. All the work happens in graphs you already maintain.

This keeps the console honest. A command that cannot be expressed as a call into
the live Blueprint is a command for a system that does not exist yet, and it
should stay on the deferred list in §5 rather than quietly become the only
caller of dead C++.

**Guarding.** Wrap registration in `#if !UE_BUILD_SHIPPING` while the game is
private. The UMG console stays, so when a Shipping build eventually needs cheats
you flip one define rather than rewriting. Anything that changes gameplay gets
`ECVF_Cheat`.

---

## 4. The eleven commands

Every one of these calls something that exists today.

| # | Command | Calls | Does |
|---|---------|-------|------|
| 1 | `dc.mana <amount>` | `Mana` | Add mana; negative subtracts; no argument prints the pool. |
| 2 | `dc.manaregen <rate>` | `ManaRegen` | Override the regen rate. Lets economy pacing be tested in a minute instead of twenty, and `0` freezes income to test a dry dungeon. |
| 3 | `dc.dig <x y> [radius]` | `Dig` | Free dig, cost bypassed, with a radius so a test chamber is one line instead of forty clicks. |
| 4 | `dc.place <ItemName> [x y] [yaw]` | `TryPlace`, `RotateItemTo` | Free placement of any of the sixteen store rows by name. `ItemNames` is the documentation, so a seventeenth row needs no console work. |
| 5 | `dc.monster <MonsterName> [x y]` | `SpawnMonster` / `BuyMonster` | Free monster placement by name from `MonsterNames`. |
| 6 | `dc.clear [items\|monsters\|all] [x y] [radius]` | needs a new graph | Remove placed items and monsters in an area. The one command here without an existing function behind it — see the note in §6. |
| 7 | `dc.theme <ThemeName>` | `ApplyTheme` | Switch theme live. Four themes to eyeball against every tinted prop, and this is the only way to do it without a new run. |
| 8 | `dc.save <0-2>` / `dc.load <0-2>` / `dc.slots` | grid `CaptureSnapshot` / `ApplySnapshot`; `UDungeonSaveSubsystem` | Save and restore a dungeon by slot. Slots are **integers 0–2** (`MaxSlots = 3`), not names, and are overwrite-only. Call the grid's capture/apply — the subsystem takes a finished `FDungeonSnapshot` and does no gameplay work itself. `dc.slots` prints `GetSlotSummary` for all three, which is nearly free. |
| 9 | `dc.ff [0\|1]` / `dc.pause [0\|1]` | `UDungeonTimeSubsystem` | Hold fast-forward, or pause. **Not** raw dilation — see the note below. |
| 10 | `dc.debug.grid [0\|1]` | `Cells`, `CoreCell`, `BreachCells`, `BfsVisit` | Overlay of cell state, the core cell, breach cells and the last BFS path. Everything above changes state you then have to verify, and the BFS result is invisible today — `FindSpawnCell` picking a cell you did not expect is exactly the bug this surfaces. |
| 11 | `dc.fog.clear` (alias `fog_clear`) | `Revealed`, `UpdateFogMask` | Reveal the whole level so everything is visible. Counterpart `dc.fog.reset` re-hides it. |

### Note on #9 — go through the time subsystem, never dilation

`UDungeonTimeSubsystem` says in its own header that it is *the only place that
writes world dilation, so two features can never fight over it*. A console
command calling `SetGlobalTimeDilation` would be the second writer, which is
exactly what that design forbids. So `dc.ff` calls `SetFastForwarding` and
`dc.pause` calls `SetPaused`, and `dc.time.reset` maps to `ResetTime`.

Three constraints come with that, and they are deliberate, not obstacles:

- Fast-forward is **single-rate** (`FastForwardScale = 4.0`), so `dc.timescale 2.5`
  has nowhere to go. An arbitrary rate is a change to the subsystem, not
  something the console should sneak past it.
- Pause is `SetGamePaused`, **not** zero dilation — the header notes timers
  would keep advancing and `GetTimeSeconds` would drift if it were. So the
  earlier plan's "`dc.timescale 0` for a hard pause" was wrong.
- `SetFastForwarding` is **refused** while paused and while a random event is in
  flight. Print what it returned rather than assuming it applied.

### Note on #11 — reveal the state, not just the material

The fog is a render-target mask: a flat `Revealed` bool array indexed
`y * GridSize + x`, painted into `FogRT` by `UpdateFogMask`, and sampled by
`FogMID` through its `FogMask` texture parameter on the `Fog` component
(`M_DungeonFog`). `RevealAround` / `RevealRadius` are what move it during play.

There are two ways to clear it, and only one is right for a console command:

- **Material swap** — point `FogMID`'s `FogMask` at a white texture, which is
  what `tmp/cellsize_fog_white.py` does. The screen clears instantly, but
  `Revealed` stays false, so the next `UpdateFogMask` repaints the fog and
  anything keyed off `Revealed` (map table reveal, UI, any future AI vision)
  still believes those cells are hidden. A console command that lies about
  state is worse than no command.
- **State first** — set every `Revealed` entry true, then call
  `UpdateFogMask` to repaint. Fog clears, stays cleared, and the rest of the
  game agrees with the screen. **Build this one.**

`dc.fog.reset` cannot be a true undo, because clearing overwrites what was
revealed. It re-hides everything and then calls
`RevealAround(CoreCell, RevealRadius)` to restore the opening state — close
enough for testing, and worth saying so in its help text rather than implying
it restores the previous run.

On the name: registering it as `dc.fog.clear` keeps it in the autocomplete
group with the rest, and the Console Manager will happily register
`fog_clear` as a second name on the same handler, so both work.

**Deferred until the systems exist** — written down so they are not rediscovered
later: `dc.wave.next`, `dc.wave.set`, `dc.core.health`, `dc.core.god`, and
killing by faction. All four were in the first draft of this plan, and all four
target code that nothing calls. Revisit when invader waves and combat ship;
`BreachCells` and `FindSpawnCell` are already in place for the spawn side.

---

## 5. Build order

### Phase 1 — registry and plumbing (no commands yet)
1. New C++ class `UDungeonDebugSubsystem : public UGameInstanceSubsystem`, in the
   **live** module only:
   `DungeonCore/Source/DungeonCore/Public/Debug/DungeonDebugSubsystem.h` and
   `.../Private/Debug/DungeonDebugSubsystem.cpp`. **Not** the root `Source/` —
   files put there compile into nothing (§2). Place the files directly and build
   with `tmp/build-dungeoncore.bat`; the New C++ Class wizard is more clicks and
   lands them in the wrong folder.
2. In `Initialize`, register one throwaway command (`dc.ping`, prints to log) and
   confirm it autocompletes in PIE. Nothing else until that works — it proves the
   registration point and the build wiring in one step.
3. Add `AActor* GetDungeonGrid()`, a `UGameplayStatics::GetAllActorsWithInterface`
   lookup, resolved **on every call, not cached** — `BP_DungeonGrid` is not
   placed in `Test.umap` or `L_NewGame`, so it is spawned per run and a pointer
   cached at `Initialize` would be null or stale after the first restart. Every
   command goes through it and prints a clear "no dungeon grid in this level"
   rather than silently doing nothing.
4. `BPI_DungeonDebug` Blueprint Interface, created in the Content Browser
   (**right-click → Blueprints → Blueprint Interface**), with one event per
   command. Add it to `BP_DungeonGrid` under
   **Class Settings → Interfaces → Add**.

### Phase 2 — economy and state (1, 2, 7, 8, 9)
Cheapest and highest value, and nothing here needs argument parsing beyond a
single number or name. Mana first: it is the smallest possible end-to-end proof
of the C++ → interface → Blueprint bridge before anything depends on it.

Check the `DungeonSaveSubsystem` reference flagged in §2 before wiring #8.

### Phase 3 — the world commands (3, 4, 5, 6, 10, 11)
These take cell coordinates. Write one shared
`ParseCell(args, index, outX, outY)` helper that defaults to the cell under the
cursor via `CellAtScreen` when coordinates are omitted — typing coordinates is
the thing that makes a console feel worse than clicking.

Match `dc.place` and `dc.monster` arguments against `ItemNames` and
`MonsterNames` case-insensitively, and print the whole array on a miss. No enum
parsing: the live names are Blueprint arrays, not C++ enums, and the arrays are
the source of truth.

For the free-cost bypass, add a `bIgnoreCost` input to `TryPlace` (and the dig
path) rather than giving the console its own placement route — a second route
drifts from the real one, and then the console stops testing the real one.
Default it to false so every existing call site is unchanged.

`dc.clear` (#6) is the one command with no existing function behind it. Build it
as a real `RemoveAt(Cell)` graph on the grid rather than console-only cleanup:
the game will need item and monster removal anyway, and there is no sell or
demolish path today.

### Phase 4 — the UMG console
1. `WBP_DevConsole`: a Border at the top of the screen, a Scroll Box of output
   text, an Editable Text Box for input. Build it in the UMG designer — no
   layout code.
2. On commit: send the text to `Exec`, append both the line and the result to the
   scroll box, keep an array of the last N entries for Up/Down recall.
3. Toggle it from whatever controller `BP_NewGameMode` actually uses — not
   `ADungeonPlayerController`. Bind **F10** for development, since backtick also
   opens Unreal's own console in editor builds and the two will fight; leave
   backtick for the packaged build.
4. Set **Input Mode UI Only** while open and restore **Game and UI** on close, or
   camera panning eats the keystrokes.

### Phase 5 — the overlay (10)
`DrawDebugString` / `DrawDebugBox` per visible cell, gated on the toggle and on a
max cell count. Draw it from `BP_DungeonGrid`, which already knows `Cells`,
`CellCenter` and `GridSize`.

---

## 6. Open questions

- **The stale root `Source/` tree** — 53 files outside the build. Delete or
  archive beside `tmp/archived-cpp-orphans/`; the waves, core-health and
  grid-state designs exist only there, so keep them readable. Now a `TODO.md`
  item of its own, and not something the console work should decide.
- **Commands the live subsystems now make possible** — `RandomEventSubsystem`
  and `DungeonDifficultySubsystem` were ruled out when this plan thought there
  was no live C++. Forcing a random event and setting difficulty are both
  strong candidates for a twelfth and thirteenth command; read those two headers
  before adding them, the way #9 was corrected by reading the time subsystem.
- **Command logging** — `UE_LOG` only, or also `AddOnScreenDebugMessage`?
  On-screen is better during PIE, where console output scrolls away behind the
  game.
- **Cheat flag on saved state** — should `dc.*` use mark a snapshot as
  "debugged", so a save made after cheating is identifiable? Cheap now,
  impossible to backfill.
