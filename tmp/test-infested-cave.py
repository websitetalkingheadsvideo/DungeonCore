"""In PIE on a Medium dungeon: workers clear the infested cave, and unguarded ones get killed by hatching eggs
(no save slot is written). Time is skipped by calling WorkPlaces."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
M = unreal.DungeonMapLibrary
n = g("GridSize"); fails = []


def check(name, ok, detail=""):
    print("CAVETEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def L(): return g("Locations")[0]
def work(seconds): call("WorkPlaces", (float(seconds),))
def spawn(kind, c): call("DebugSpawnMonster", (kind, c % n, c // n))
def text(): return M.get_clearing_text(L(), g("WorkerCells"), n)
def kinds(): return sorted(m % 4 for m in g("MonsterIdx"))
def clear(): unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level"); assert not kinds()


def setup():
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = unreal.DungeonLocationType.INFESTED_CAVE, "Infested Cave", 9, 9, 3, 3, True
    C = list(g("Cells")); R = list(g("Revealed")); cells = list(M.get_location_cells(l, n))
    for c in cells: C[c] = 1; R[c] = True
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
    call("ApplySnapshot", (s,)); clear(); work(0.01); return cells


cells = setup(); check("it has a label that asks for a guard", len(g("WorkLabels")) == 1 and "guard" in text(), text())
work(600); check("nothing hatches in an empty cave", L().hatch_time == 0 and L().work_done == 0)
spawn(1, cells[0]); work(600); check("a guard alone clears nothing", L().work_done == 0 and kinds() == [1], text())
clear(); spawn(0, cells[4]); work(60); check("one worker clears", abs(L().work_done - 60) < 2 and "NO GUARD" in text(), text())
work(50); check("safe before 2 minutes", kinds() == [0])
work(15); check("then an egg kills him", kinds() == [] and g("WorkerCount") == 0, kinds())
spawn(0, cells[4]); spawn(0, cells[5]); work(100); spawn(1, cells[3]); work(100); check("a guard keeps them safe", kinds() == [0, 0, 1] and "NO GUARD" not in text(), text())
held = L().hatch_time; check("the clock waits, it does not start over", abs(held - 100) < 2, held)
snap = call("CaptureSnapshot"); done = L().work_done; call("ApplySnapshot", (snap,)); check("progress and danger survive a load", abs(L().work_done - done) < 1 and abs(L().hatch_time - held) < 1)
check("locked until cleared", not call("CanPlaceAt", (cells[8] % n, cells[8] // n)), g("PlaceReason"))
call("SendWorkersToDig"); check("digging elsewhere does not pull them off", not any(g("MonsterMoving")))
g0 = [i for i, m in enumerate(g("MonsterIdx")) if m % 4][0]; call("RemoveMonsterAt", (g0,)); work(25); check("lose the guard and one dies", kinds() == [0], kinds())
spawn(1, cells[3]); spawn(0, cells[5]); left = 1200 - L().work_done; before = len(g("DressParts")); work(left / 2 + 2)
check("cleared after 20 minutes of work", L().cleared and kinds() == [0, 0, 1], left)
check("a plain room", len(g("WorkLabels")) == 0 and len(g("DressParts")) < before and all(call("CanPlaceAt", (c % n, c // n)) for c in cells), g("PlaceReason"))
g0 = [i for i, m in enumerate(g("MonsterIdx")) if m % 4][0]; call("RemoveMonsterAt", (g0,)); work(500); check("no more eggs", kinds() == [0, 0])
print("CAVETEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
