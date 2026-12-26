"""In PIE on a Medium dungeon: ghosts wake in a found Dark Cathedral after 2 minutes, workers cleanse it, the scenery stays
(no save slot is written). Time is skipped by calling WorkPlaces."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T, M = unreal.DungeonLocationType, unreal.DungeonMapLibrary
n = g("GridSize"); fails = []; BAIT = 6


def check(name, ok, detail=""):
    print("GHOSTTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def L(i): return g("Locations")[i]
def cells(i): return list(M.get_location_cells(L(i), n))
def work(seconds): call("WorkPlaces", (float(seconds),))
def spawn(kind, c): call("DebugSpawnMonster", (kind, c % n, c // n))
def clear(): unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level")
def text(): return M.get_clearing_text(L(0), g("WorkerCells"), n)
def ghosts(): h = g("Haunt"); return h.get_ghost_count() if h else 0
def can(c): return call("CanPlaceAt", (c % n, c // n))
def says(): w = g("HUD").get_editor_property("Txt_Will"); return str(w.get_text())


def load(found):
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = T.DARK_CATHEDRAL, "Dark Cathedral", 21, 15, 3, 5, found
    C = list(g("Cells")); R = list(g("Revealed"))
    for c in M.get_location_cells(l, n) if found else (): C[c] = 1; R[c] = True
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
    call("ApplySnapshot", (s,)); clear(); work(0.01)


load(False); work(300); check("hidden: no ghosts, no clock", ghosts() == 0 and L(0).haunt_time == 0)
load(True); parts = len(g("DressParts")); check("found: quiet, with a label", ghosts() == 0 and len(g("WorkLabels")) == 1 and "to cleanse" in text(), text())
work(110); check("still quiet before 2 minutes", ghosts() == 0 and not M.is_haunted(L(0)))
work(15); check("then the ghosts wake", ghosts() == 3 and M.is_haunted(L(0)) and "HAUNTED" in text(), text()); check("Will says so", "Dark Cathedral" in says() and "cleanse" in says(), says())
h = g("Haunt"); K = h.get_components_by_class(unreal.SkeletalMeshComponent); mid = grid.get_actor_location() + unreal.Vector((21 + 1.5 - n / 2) * 300, (15 + 2.5 - n / 2) * 300, 0); far = 0
for _ in range(200):
    work(1.7)
    for k in K: d = k.get_world_location() - mid; far = max(far, abs(d.x) / 450, abs(d.y) / 750)
check("they drift but never leave the room", 0.6 < far < 1.0, round(far, 2))
spawn(1, cells(0)[0]); done = L(0).work_done; work(60); check("a minion does not cleanse", L(0).work_done == done); clear()
check("nothing can be placed yet", not any(map(can, cells(0))), g("PlaceReason"))
spawn(0, cells(0)[1]); spawn(0, cells(0)[4]); spawn(0, cells(0)[7]); work(60); check("two workers count, a third adds nothing", abs(L(0).work_done - 120) < 2, text())
call("SendWorkersToDig"); check("digging elsewhere does not pull them off", not any(g("MonsterMoving")))
snap = call("CaptureSnapshot"); call("ApplySnapshot", (snap,)); work(0.01); check("haunting and progress survive a load", ghosts() == 3 and L(0).work_done >= 119, text())
work(560); check("cleansed after 20 minutes of work", L(0).cleared and ghosts() == 0 and len(g("WorkLabels")) == 0)
check("the scenery stays", len(g("DressParts")) == parts - 1, (parts, len(g("DressParts")))); clear()
ok = [c for c in cells(0) if can(c)]; check("empty squares take items with nobody in it", 0 < len(ok) < 15, len(ok))
snap = call("CaptureSnapshot"); call("ApplySnapshot", (snap,)); work(300); check("stays quiet for good, also after a load", ghosts() == 0 and L(0).cleared and len(g("DressParts")) == parts - 1)
print("GHOSTTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
