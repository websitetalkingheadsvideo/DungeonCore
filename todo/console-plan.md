# Dungeon Core — Developer Console Plan

Plan written 2026-12-21. Covers an in-game console and the first eleven commands.
Revised the same day after auditing which systems are actually live — see §2.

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

**No Blueprint in this project references the C++ module. At all.** Searched
`BP_DungeonGrid`, `BP_DungeonCore`, `BP_DungeonRoamer`, `BP_NewGameMode`,
`WBP_DungeonHUD` and `WBP_NewGame` for every public C++ class and function
name — zero hits. Their parent classes are stock `Engine.Actor`,
`Engine.GameModeBase` and `UMG.UserWidget`, not `ADungeonPlayerController`,
`UDungeonHudWidget` or `UDungeonRunSetupWidget`. `L_NewGame` sets
`BP_NewGameMode`, overriding the `DungeonGameMode` in `DefaultEngine.ini`.

So the whole C++ track — `UDungeonSimSubsystem`, `UDungeonGridState`,
`ADungeonPlayerController`, `ADungeonChunkActor`, `UDungeonContentSubsystem`,
the widget classes — is unreferenced by the running game. **Mana living in
Blueprint is not a one-off; it is the pattern.**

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

**To verify in the editor:** `BP_DungeonGrid` references a class named
`DungeonSaveSubsystem` (the string `Default__DungeonSaveSubsystem` is in the
asset), but there is no such C++ class in `Source/` and no such asset under
`Content/`. Either it is somewhere this audit missed, or it is a dangling
reference to a deleted class — which would show as a graph error. Worth opening
the Blueprint and checking the save nodes before building #8 on top of them.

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
| 8 | `dc.save <slot>` / `dc.load <slot>` | `SaveToSlot`, `LoadFromSlot`, `ApplySnapshot`, `RestoreMonsters` | Save and restore a dungeon state by slot. Promoted from "already covered by F5/F9" once the audit showed that controller is not in use. Named slots beat one quicksave for keeping a known-good layout to return to. |
| 9 | `dc.timescale <mult>` | engine | World time dilation. Engine-level, so it works regardless of which track owns what; `0` is a hard pause for inspecting a frame. |
| 10 | `dc.debug.grid [0\|1]` | `Cells`, `CoreCell`, `BreachCells`, `BfsVisit` | Overlay of cell state, the core cell, breach cells and the last BFS path. Everything above changes state you then have to verify, and the BFS result is invisible today — `FindSpawnCell` picking a cell you did not expect is exactly the bug this surfaces. |
| 11 | `dc.fog.clear` (alias `fog_clear`) | `Revealed`, `UpdateFogMask` | Reveal the whole level so everything is visible. Counterpart `dc.fog.reset` re-hides it. |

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
1. New C++ class `UDungeonDebugSubsystem : public UGameInstanceSubsystem` under
   `Source/DungeonCore/Public/Debug/` and `Private/Debug/`. In the editor use
   **Tools → New C++ Class → Show All Classes → GameInstanceSubsystem**, name it
   `DungeonDebugSubsystem`; then move the files into a `Debug` folder and fix the
   two include paths, which Unreal does not do for you.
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

- **What happens to the C++ track.** Two systems were already known to be
  superseded by Blueprint; the audit says all of them are. `Source/DungeonCore`
  is roughly 25 files that nothing runs. Decide whether it gets deleted, revived
  as the real sim, or left parked — but it should not be decided *by* the console
  work, and the console should not become its only caller. This belongs in
  `TODO.md` as its own line.
- **`DungeonSaveSubsystem`** — dangling reference or something this audit missed.
  Blocks nothing except #8.
- **Command logging** — `UE_LOG` only, or also `AddOnScreenDebugMessage`?
  On-screen is better during PIE, where console output scrolls away behind the
  game.
- **Cheat flag on saved state** — should `dc.*` use mark a snapshot as
  "debugged", so a save made after cheating is identifiable? Cheap now,
  impossible to backfill.
