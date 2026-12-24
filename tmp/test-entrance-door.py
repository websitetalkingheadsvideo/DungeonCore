"""In PIE with a dungeon started: Entrance doors start closed, open, seal, save and reload (no save slot is written).
Leaves four Entrances up, two open, for a look; run with nothing else placed on the edge."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
old = grid.call_method("CaptureSnapshot"); old.set_editor_property("Locations", []); grid.call_method("ApplySnapshot", (old,))  # no hidden places to dig into
g = grid.get_editor_property
call = grid.call_method
fails = []
n = g("GridSize"); core = n // 2; cs = g("CellSize")


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("DOORTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


for dx, dy in ((-1, 0), (0, 1), (1, 0), (0, -1)):
    x, y = core + 2 * dx, core + 2 * dy
    while not g("Mountain")[y * n + x]:
        cmd(f"dc.dig {x} {y}"); x, y = x + dx, y + dy
br = sorted(g("BreachCells"))
check("a bare cave mouth is open", all(call("IsBreachOpen", (b,)) for b in br))
check("a room square is not a way in", not call("IsBreachOpen", ((core + 1) * n + core + 1,)))
for b in br: cmd("dc.mana 100"); cmd(f"dc.place entrance {b % n} {b // n}")
leaves = list(g("EntranceLeaves"))
check("one door per Entrance", len(leaves) == 4 and sorted(g("EntranceLeafCells")) == br and len(g("EntranceClicks")) == 4)
check("a light at each lantern", len(g("EntranceLamps")) == 16)
check("new Entrances are sealed", not any(call("IsBreachOpen", (b,)) for b in br))
loc = grid.get_actor_location()
for b, leaf in zip(g("EntranceLeafCells"), leaves):
    c, half = unreal.SystemLibrary.get_component_bounds(leaf)[0:2]
    ex, ey = (c.x - loc.x) / cs + (n - 1) / 2 - b % n, (c.y - loc.y) / cs + (n - 1) / 2 - b // n
    check(f"closed door sits in its doorway {b % n},{b // n}", abs(max(abs(ex), abs(ey)) - .5) < .03 and min(abs(ex), abs(ey)) < .03, f"{ex:.3f} {ey:.3f}")
yaw = list(g("ItemYaw"))
check("clicking opens it", call("ToggleEntranceAt", (br[0],)) and call("IsBreachOpen", (br[0],)))
check("only that one", not any(call("IsBreachOpen", (b,)) for b in br[1:]))
check("clicking again seals it", call("ToggleEntranceAt", (br[0],)) and not call("IsBreachOpen", (br[0],)) and list(g("ItemYaw")) == yaw)
check("other squares have no door", not call("ToggleEntranceAt", (core * n + core + 1,)))
for b in br[:2]: call("ToggleEntranceAt", (b,))
snap = call("CaptureSnapshot")
cmd("dc.clear items level"); check("clearing removes the doors", not g("EntranceLeaves") and not g("EntranceClicks") and not g("EntranceLamps") and all(call("IsBreachOpen", (b,)) for b in br))
call("ApplySnapshot", (snap,))
check("open and closed come back on load", [call("IsBreachOpen", (b,)) for b in br] == [True, True, False, False] and len(g("EntranceLeaves")) == 4)
for b in br[:2]: call("ToggleEntranceAt", (b,))   # shut again, so the swing itself can be watched
for b in br[:2]: call("ToggleEntranceAt", (b,))
print("DOORTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
