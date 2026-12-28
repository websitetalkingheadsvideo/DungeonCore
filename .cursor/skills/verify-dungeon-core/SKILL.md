---
name: verify-dungeon-core
description: >-
  Prove a Dungeon Core gameplay change by running the game, not by rereading
  the code. Runs all the play tests in the open Unreal Editor and gives one
  verdict per test. Use after changing BP_DungeonGrid, dungeon C++, digging,
  fog, placing items, workers, monsters, hidden places, Entrances or saves;
  when a bug is reported there; or for "run the tests", "verify it", "did that
  break anything". Not for art, materials, meshes, docs or gallery work.
---

# Verify Dungeon Core

A change can compile and still break the game. Run it, then show the result.

Slow or stuttering: [perf-symptoms](../perf-symptoms/SKILL.md). Moves or feels
wrong: [game-feel-symptoms](../game-feel-symptoms/SKILL.md).

## Rules

1. **See it fail first.** Before fixing a bug, write or pick a test that shows
   it, and run it on the current build. A test that already passes proves nothing.
2. **Test the neighbours.** Digging, fog, placing, pathing and saving share one
   grid. After a change, run everything, not just the test for the thing you touched.
3. **Go just past the limit.** A third worker where two count, one square out of
   range, one mana short. The change should hold at its limit and stop there.
4. **Never hand over a red test without saying so.** Fix it, or name it plainly
   as not passing, including one that was failing before you started. Never loosen
   a test to make it pass.

Also:

- If two fixes built on the same idea both fail, stop. Write the idea down and
  test that before trying a third.
- `NO VERDICT` and `not checked` are not passes. Report them.
- A test passing does not mean it looks right. Andy judges looks.

## Run it

On Andy's PC, from the project folder. **Run it yourself; never ask him to.**

```
python .cursor/skills/verify-dungeon-core/scripts/run_all.py --doctor
python .cursor/skills/verify-dungeon-core/scripts/run_all.py
python .cursor/skills/verify-dungeon-core/scripts/run_all.py fog gollum
python .cursor/skills/verify-dungeon-core/scripts/run_all.py --file tmp/my-new-test.py
```

- **Doctor** changes nothing. Run it first, and whenever a run acts strangely.
- Needs one Unreal Editor open on `L_NewGame`. If another level is open, ask Andy
  before switching. If Unreal is not answering, say so and stop
  ([mcp-down-stop](../../rules/mcp-down-stop.mdc)).
- Everything takes about 3 minutes. Start it as a background process and read the
  output as it comes; one line prints per test. One call with no answer for 2 minutes is stuck and ends the run.
- It stops any play session that is running, and starts a new dungeon for each group.
- Compile C++ and Blueprints first. The run tests what the editor has loaded.

| Verdict | Means |
| --- | --- |
| `PASS` | The test said every check passed |
| `FAIL` | At least one check failed; the lines are printed |
| `KNOWN` | Failed only in the exact way listed in `KNOWN` in the script |
| `CRASH` | The script broke partway |
| `NO VERDICT` | It finished without saying pass or fail |

**Evidence:** full output is kept in `DungeonCore/Saved/Verify/<date>.txt`.
**Saves:** slots are copied before the run and compared after. If one changed, the
copies stay and the run says where. Never delete those without asking.

## What each test covers

| You changed | Tests (all in `tmp/`) |
| --- | --- |
| Digging, grid, mountain edge | `test-cave-mouth`, `test-commands` |
| Fog | `test-fog`, `test-fog-hints`, `test-rock-fog` |
| Where hidden places land, finding them | `test-location-layouts`, `test-locations` |
| Jobs in places | `test-lake-clearing`, `test-vein-camp`, `test-infested-cave` |
| Gollum | `test-gollum` |
| Dark Cathedral ghosts | `test-ghosts` |
| Rat Nest, chewed generators | `test-rat-nest` |
| Monsters standing on rocks | `test-stand-on-rocks` |
| Clicking the Monster Generator | `test-generator-click` |
| Placing rules, Will's refusals | `test-place-rules`, `test-label-squares`, `test-will-says` |
| Mana Reservoir | `test-reservoir` |
| Entrance and its door, theme lamps | `test-entrance`, `test-entrance-door`, `test-entrance-themes` |
| Monster walking | `test-walk-past-items` |
| Removing items and monsters | `test-remove`, `test-clear` |
| Saving and loading | `test-snapshot-items`, `check-loads` |

**No test yet:** random events, Hero spawns, settings, inventory, cinematic view.
Buying a monster is only touched by `test-vein-camp`, for the worker limit.
Combat, raids and core health do not exist yet; give each its own test as it is built.

**Left out on purpose:** `test-grid-write` and `check-store-icons` change and save
real assets, so never run them as tests. `test-dc-mana`, `test-grid-rebuild`,
`test-overlay` and `check-mountain` only print information.

**Test saves:** `test-rock-fog`, `test-entrance`, `test-snapshot-items` and
`check-loads` load slot 0 (small map) and slot 1 (medium). If a slot is empty the
runner makes a save there and removes it at the end. It never writes over a save
Andy made. Run those tests through the runner, or they load nothing and pass anyway.

**Known gap:** `test-commands` checks saving only when a save slot is empty. Keep slot 2 free.

## Adding a test

1. Copy the shape of `tmp/test-reservoir.py`: find the grid, `check(name, ok, detail)`,
   and end with `NAME RESULT ALL PASS` or `NAME RESULT FAILED: [...]`.
2. Skip time by calling the game's own functions (`WorkPlaces`, `HuntPlaces`).
   Do not wait on the clock.
3. Take luck out: set the chance to 0 or 1, as `test-gollum` does. For new systems
   with dice (combat, raids, events), roll from an `FRandomStream` seeded from the
   run seed, and log the seed, so a bad fight can be replayed.
4. Never write a save slot that is in use.
5. Watch it fail once, then add it to `GROUPS` in `scripts/run_all.py` and to the table above.
