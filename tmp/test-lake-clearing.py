"""In PIE on a Medium dungeon: workers clear a lake and it becomes a plain room (no save slot is written).
Time is skipped by calling WorkPlaces with minutes of work, not by waiting."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T, M = unreal.DungeonLocationType, unreal.DungeonMapLibrary
SPOTS = [(T.UNDERGROUND_LAKE, "Underground Lake", 9, 9, 3, 3), (T.UNDERGROUND_LAKE_ISLAND, "Underground Lake", 16, 9, 3, 3), (T.BANDIT_CAMP, "Bandit Camp", 23, 16, 3, 3)]
n = g("GridSize"); fails = []


def check(name, ok, detail=""):
    print("LAKETEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def L(i): return g("Locations")[i]
def cells(i): return list(M.get_location_cells(L(i), n))
def work(minutes): call("WorkPlaces", (minutes * 60.0,))
def spawn(kind, c): call("DebugSpawnMonster", (kind, c % n, c // n))
def text(i): return M.get_clearing_text(L(i), g("WorkerCells"), n)
def near(a, b): return abs(a - b) < 3.0  # the game's own tick adds a little


C = list(g("Cells")); R = list(g("Revealed")); out = []
for kind, name, x, y, sx, sy in SPOTS:
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = kind, name, x, y, sx, sy, True
    out.append(l)
    for c in M.get_location_cells(l, n): C[c] = 1; R[c] = True
s = call("CaptureSnapshot"); s.set_editor_property("Locations", out); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
call("ApplySnapshot", (s,)); lake, isle, camp = 0, 1, 2

check("one label per lake", len(g("WorkLabels")) == 2)
work(5); check("nothing happens with no workers", L(lake).work_done == 0, text(lake))
spawn(1, cells(lake)[0]); work(5); check("a minion does not count", L(lake).work_done == 0)
spawn(0, cells(lake)[4]); work(5); check("one worker, 5 minutes = a quarter", near(L(lake).work_done, 300), text(lake))
check("the other lake is untouched", L(isle).work_done == 0)
spawn(0, cells(lake)[5]); work(2); check("two workers go twice as fast", near(L(lake).work_done, 540), text(lake))
spawn(0, cells(lake)[3]); work(1); check("a third adds nothing", near(L(lake).work_done, 660), text(lake))
who = [i for i, m in enumerate(g("MonsterIdx")) if m % 4 == 0 and g("MonsterCell")[i] in cells(lake)]
call("SendWorkersToDig"); check("digging elsewhere does not pull them off", len(who) == 3 and not any(g("MonsterMoving")[i] for i in who))
snap = call("CaptureSnapshot"); call("ApplySnapshot", (snap,)); check("progress survives a load", near(L(lake).work_done, 660) and not L(lake).cleared, text(lake))
check("still locked", not call("CanPlaceAt", (cells(lake)[4] % n, cells(lake)[4] // n)), g("PlaceReason"))
before = len(g("DressParts")); work(5)
check("cleared at 20 minutes of work", L(lake).cleared and not L(isle).cleared)
check("the water is gone, the rest stays", 0 < len(g("DressParts")) < before and len(g("WorkLabels")) == 1, (before, len(g("DressParts"))))
check("every square takes an item", all(call("CanPlaceAt", (c % n, c // n)) for c in cells(lake)), g("PlaceReason"))
call("SendWorkersToDig"); snap = call("CaptureSnapshot"); call("ApplySnapshot", (snap,)); check("stays cleared after a load", L(lake).cleared and len(g("WorkLabels")) == 1)
spawn(0, cells(camp)[4]); work(30); check("workers can't clear a bandit camp", not L(camp).cleared and L(camp).work_done == 0)
print("LAKETEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
