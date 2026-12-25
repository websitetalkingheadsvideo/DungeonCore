"""In PIE on a Medium dungeon: Gollum hunts from his island by the rules (no save slot is written).
Time is skipped by calling HuntPlaces, and luck is taken out by setting his chances to 0 or 1."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
S = unreal.DungeonSneakerState
n = g("GridSize"); core = n // 2; fails = []
cell = lambda x, y: y * n + x


def check(name, ok, detail=""):
    print("GOLTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def gol(): return g("Gollum")
def hunt(seconds): call("HuntPlaces", (seconds,))
def spawn(kind, x, y): call("DebugSpawnMonster", (kind, x, y))
def total(): return len(g("MonsterIdx"))
def clear(): unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level"); assert total() == 0


def setup():
    """An island lake above the core with one straight tunnel to it, and nobody about."""
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = unreal.DungeonLocationType.UNDERGROUND_LAKE_ISLAND, "Underground Lake", 16, 5, 3, 3, True
    C = list(g("Cells")); R = list(g("Revealed"))
    for c in list(unreal.DungeonMapLibrary.get_location_cells(l, n)) + [cell(17, y) for y in range(8, core)]: C[c] = 1; R[c] = True
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
    s.set_editor_property("Sneaker", unreal.DungeonSneakerSave())
    call("ApplySnapshot", (s,)); clear(); hunt(0.01)


def luck(spot):
    gol().set_editor_property("SpotChance", spot); gol().set_editor_property("GlimpseChance", 0.0)


def until(test, limit=240):
    for t in range(limit):
        if test(): return t
        hunt(1.0)
    return None


setup(); home = cell(17, 6)
check("he wakes on the island", gol() is not None and gol().get_cell() == home and gol().get_state() == S.RESTING)
check("5% to be noticed", abs(gol().get_editor_property("SpotChance") - .05) < 1e-6)
check("unseen at rest", not gol().is_shown())

luck(0.0); spawn(0, 17, 13); hunt(55.0); check("quiet for the first minute", total() == 1 and gol().get_cell() == home)
seen = []; hit = until(lambda: (seen.append((gol().get_state(), gol().is_shown())), gol().get_state() == S.STRIKING)[1])
check("he goes for a lone worker", hit is not None, f"{hit}s after resting")
check("never seen on the way", hit is not None and not any(shown for st, shown in seen if st == S.HUNTING))
check("seen as he strikes", gol().is_shown()); hunt(1.0)
check("the worker dies", total() == 0 and gol().get_state() == S.FLEEING, g("WorkerCount"))
until(lambda: gol().get_state() == S.RESTING); check("he runs home and rests", gol().get_cell() == home and gol().get_state() == S.RESTING)

spawn(1, 17, 13); hunt(170.0); check("rests 3 minutes", total() == 1)
check("a lone minion is prey too", until(lambda: total() == 0) is not None)

setup(); luck(0.0); spawn(0, 17, 13); spawn(0, 17, 14); check("pairs are safe", until(lambda: total() < 2) is None, [c // n for c in g("MonsterCell")])
clear(); spawn(2, 17, 13); check("an elite is safe alone", until(lambda: total() < 1) is None)

setup(); luck(1.0); spawn(0, 17, 13); t = until(lambda: gol().get_state() == S.FLEEING)
check("noticed: shown, and runs home without a kill", t is not None and gol().is_shown() and total() == 1,
      (t, str(gol().get_state()), gol().is_shown(), total(), gol().get_cell() // n, gol().get_editor_property("SpotChance"), [c // n for c in g("MonsterCell")]))

setup(); luck(0.0); spawn(0, 17, 13); until(lambda: gol().get_state() == S.HUNTING and gol().get_cell() != home); at = gol().get_cell()
snap = call("CaptureSnapshot"); call("ApplySnapshot", (snap,)); hunt(0.01)
check("comes back on load where he was", gol() is not None and gol().get_cell() == at and gol().get_state() == S.HUNTING, (at % n, at // n))

clear(); spawn(0, 17, 5); spawn(0, 17, 7); call("WorkPlaces", (1300.0,)); hunt(0.01)
check("clearing the lake drives him off", g("Locations")[0].cleared and len(unreal.GameplayStatics.get_all_actors_of_class(world, unreal.DungeonSneaker)) == 0)
hunt(5.0); check("and he stays gone", len(unreal.GameplayStatics.get_all_actors_of_class(world, unreal.DungeonSneaker)) == 0)
print("GOLTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
