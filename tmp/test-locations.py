"""In PIE on a fresh dungeon: dig to every hidden place, check it opens, saves and reloads (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
M = unreal.DungeonMapLibrary
FALL = unreal.DungeonLocationType.WATERFALL_ENTRANCE
fails = []
n = g("GridSize"); core = n // 2


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("LOCTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def places(): return list(g("Locations"))
def cells(l): return list(M.get_location_cells(l, n))
def opened(): return [l.revealed for l in places()]
def flat(ls): return [(l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed) for l in ls]


L = places()
check("places for this map size", len(L) == {25: 3, 35: 5, 49: 8}[n], [f"{l.name} {l.x},{l.y} {l.size_x}x{l.size_y}" for l in L])
check("all hidden at the start", not any(opened()) and all(g("Cells")[c] == 0 and not g("Revealed")[c] for l in L for c in cells(l)))
first = flat(L)
cmd(f"dc.dig {core} {core - 2}"); check("digging elsewhere finds nothing", not any(opened()))

for k in range(len(L)):
    l = places()[k]
    if l.revealed: print("LOCTEST note", l.name, "was opened by an earlier tunnel"); continue
    before = opened()
    # Walk from the core to the square beside the place, stopping the moment it opens.
    tx, ty = min(((c % n, c // n) for c in cells(l)), key=lambda p: abs(p[0] - core) + abs(p[1] - core))
    x, y = core, core
    while not places()[k].revealed and (x, y) != (tx, ty):
        step = (1 if tx > x else -1, 0) if abs(tx - x) >= abs(ty - y) else (0, 1 if ty > y else -1)
        x, y = x + step[0], y + step[1]
        touching = any(abs(c % n - x) + abs(c // n - y) <= 1 for c in cells(l))
        cmd(f"dc.dig {x} {y}")
        if places()[k].revealed != touching: check(f"{l.name} opens only when touched", False, (x, y)); break
    C, R = g("Cells"), g("Revealed")
    check(f"{l.name} opens whole", places()[k].revealed and all(C[c] == 1 and R[c] for c in cells(l)) and (x, y) != (tx, ty), f"from {x},{y}")
    if l.type == FALL: check("the waterfall is a way in", len(set(cells(l)) & set(g("BreachCells"))) == 1)
    else:
        check(f"{l.name} is a room", all(g("RoomId")[c] > 0 for c in cells(l)))
        check(f"{l.name} does not open the mountain", not set(cells(l)) & set(g("BreachCells")))

fall = next(l for l in places() if l.type == FALL); door = (set(cells(fall)) & set(g("BreachCells"))).pop()
cmd("dc.mana 100"); cmd(f"dc.place entrance {door % n} {door // n}")
check("no Entrance until a monster holds the waterfall", g("Placed")[door] == 0)
call("DebugSpawnMonster", (1, door % n, door // n)); s = call("CaptureSnapshot")
for k in ("MonsterCell", "MonsterTarget", "MonsterNext"): s.set_editor_property(k, [door])  # a new monster steps out into the tunnel on some maps
call("ApplySnapshot", (s,))
cmd(f"dc.place entrance {door % n} {door // n}")
check("an Entrance fits on the waterfall", g("Placed")[door] == 18 and not call("IsBreachOpen", (door,)),
      (door % n, door // n, g("PlaceReason"), g("Placed")[door], [(c % n, c // n) for c in g("MonsterCell")]))
check("found places are furnished", len(g("DressParts")) >= 5 * len(L))
check("nothing moved", [f[:-1] for f in flat(places())] == [f[:-1] for f in first])

snap = call("CaptureSnapshot"); was = flat(places()); parts = len(g("DressParts"))
old = call("CaptureSnapshot"); old.set_editor_property("Locations", []); call("ApplySnapshot", (old,))
check("a save from before places existed loads with none", not places() and not g("DressParts") and g("Cells")[door] == 1)
call("ApplySnapshot", (snap,))
check("found places come back on load", flat(places()) == was and len(g("DressParts")) == parts and all(opened()) and g("Placed")[door] == 18)
far = max(places(), key=lambda l: l.type != FALL and abs(l.x - core) + abs(l.y - core)); C = list(g("Cells")); ls = places()
for l in ls:
    if (l.x, l.y) == (far.x, far.y): l.revealed = False
for c in cells(far): C[c] = 0
near = {c + d for c in cells(far) for d in (1, -1, n, -n)}
for c in near: C[c] = 0
hid = call("CaptureSnapshot"); hid.set_editor_property("Locations", ls); hid.set_editor_property("Cells", C); call("ApplySnapshot", (hid,))
k = next(i for i, l in enumerate(places()) if (l.x, l.y) == (far.x, far.y))
check("a hidden place stays hidden on load", not opened()[k] and sum(opened()) == len(ls) - 1)
cmd(f"dc.dig {far.x - 1} {far.y}"); check("and can still be found after", opened()[k])
print("LOCTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
