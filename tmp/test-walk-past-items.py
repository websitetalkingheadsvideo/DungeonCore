"""In PIE on a Medium dungeon: monsters walk through an Entrance, go around other items, and never get stuck
walking in place (no save slot is written). First case is Andy's own dungeon, 24 Dec 2026."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
n = g("GridSize"); fails = []; ENTRANCE, BAIT = 18, 7
cell = lambda x, y: y * n + x
xy = lambda c: (c % n, c // n)
base = call("CaptureSnapshot")


def check(name, ok, detail=""):
    print("WALKTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def setup(opened, items, monsters):
    C = [0] * (n * n); P = [0] * (n * n)
    for c in range(n * n):
        if base.get_editor_property("Cells")[c] == 2: C[c] = 2
    for p in opened: C[cell(*p)] = 1
    for p, k in items.items(): P[cell(*p)] = k
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", []); s.set_editor_property("Cells", C)
    s.set_editor_property("Revealed", [bool(c) for c in C]); s.set_editor_property("Placed", P)
    call("ApplySnapshot", (s,)); unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level")
    for k, at in monsters: call("DebugSpawnMonster", (k, 17, 17))
    s = call("CaptureSnapshot"); at = [cell(*p) for _, p in monsters]; half = (n - 1) / 2
    for k in ("MonsterCell", "MonsterTarget", "MonsterNext"): s.set_editor_property(k, at)
    s.set_editor_property("MonsterMoving", [False] * len(at)); s.set_editor_property("MonsterManual", [False] * len(at))
    s.set_editor_property("MonsterPos", [unreal.Vector((p[0] - half) * g("CellSize"), (p[1] - half) * g("CellSize"), 0) for _, p in monsters])
    call("ApplySnapshot", (s,))


def order(m, x, y):
    if g("SelectedMonster") != m: call("SelectMonster", (m,))
    call("OrderMove", (x, y))


def walk(ticks=6000):
    path = [[xy(c)] for c in g("MonsterCell")]
    for _ in range(ticks):
        if not any(g("MonsterMoving")): break
        for m in range(len(path)):
            call("MoveMonster", (m,)); c = xy(g("MonsterCell")[m])
            if c != path[m][-1]: path[m].append(c)
    return path


def at(m): return xy(g("MonsterCell")[m])
def idle(): return not any(g("MonsterMoving"))


tunnel = [(17, y) for y in range(19, 30)]
setup(tunnel + [(16, 29)], {(17, 29): ENTRANCE}, [(0, (16, 29))])
check("the Entrance is there and shut", g("Placed")[cell(17, 29)] == ENTRANCE and not call("IsBreachOpen", (cell(17, 29),)))
order(0, 17, 26); p = walk(); check("a worker behind an Entrance walks out through it", at(0) == (17, 26) and (17, 29) in p[0] and idle(), p)
order(0, 17, 29); walk(); check("and can stand in it", at(0) == (17, 29) and idle())
order(0, 16, 29); walk(); check("and go back", at(0) == (16, 29) and idle())

loop = tunnel + [(16, y) for y in range(22, 27)]
setup(loop, {(17, 24): BAIT}, [(1, (17, 28))])
order(0, 17, 20); p = walk(); check("goes around an item", at(0) == (17, 20) and (17, 24) not in p[0] and idle(), p)

setup(tunnel, {(17, 24): BAIT}, [(1, (17, 28)), (0, (17, 27))])
order(0, 17, 20); check("no way through: stays put, not walking in place", at(0) == (17, 28) and idle())
call("AutoMove", (1, cell(17, 20))); check("a worker is not sent there either", at(1) == (17, 27) and idle())
order(0, 17, 24); check("can't be sent onto an item", idle() and at(0) == (17, 28))
order(0, 17, 26); walk(); check("still moves where it can", at(0) == (17, 26) and idle())

setup(tunnel, {}, [(1, (17, 28))])
order(0, 17, 20); call("MoveMonster", (0,)); P = list(g("Placed")); P[cell(17, 24)] = BAIT; s = call("CaptureSnapshot"); s.set_editor_property("Placed", P); call("ApplySnapshot", (s,))
walk(); check("an item dropped in the way stops it cleanly", idle() and at(0)[1] > 24, at(0))

setup(tunnel, {(17, 25): BAIT}, [(0, (17, 25))])
order(0, 17, 21); walk(); check("a monster under a new item can step off", at(0) == (17, 21) and idle(), at(0))

setup(loop, {}, [(0, (17, 28)), (0, (17, 20)), (1, (16, 24))])
order(0, 17, 21); order(1, 17, 29); order(2, 17, 27); walk(); check("three at once all arrive", [at(0), at(1), at(2)] == [(17, 21), (17, 29), (17, 27)] and idle(), [at(0), at(1), at(2)])
print("WALKTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
