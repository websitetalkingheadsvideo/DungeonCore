"""In PIE on a Medium dungeon: workers mine the vein for mana and loot the camp for a free Loot Bait
(no save slot is written). Time is skipped by calling WorkPlaces."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T, M = unreal.DungeonLocationType, unreal.DungeonMapLibrary
n = g("GridSize"); fails = []; BAIT = 6


def check(name, ok, detail=""):
    print("VEINTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def L(i): return g("Locations")[i]
def cells(i): return list(M.get_location_cells(L(i), n))
def work(seconds): call("WorkPlaces", (float(seconds),))
def spawn(kind, c): call("DebugSpawnMonster", (kind, c % n, c // n))
def text(i): return M.get_clearing_text(L(i), g("WorkerCells"), n)
def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)
def mana(): return round(g("Mana"), 2)
def set_mana(v): cmd("dc.mana -99999"); cmd(f"dc.mana {v}")
def clear(): cmd("dc.clear monsters level")
def row(): return next(str(w.get_editor_property("Txt").get_text()) for w in unreal.WidgetLibrary.get_all_widgets_of_class(world, unreal.load_class(None, "/Game/UI/WBP_StoreItem.WBP_StoreItem_C"), False) if w.get_editor_property("ItemIndex") == BAIT)


def earned(seconds):
    set_mana(0); work(seconds); return mana()


def load(found):
    out = []; C = list(g("Cells")); R = list(g("Revealed"))
    for kind, name, x, y, s in ((T.VEIN_OF_ORE, "Vein of Ore", 9, 9, 2), (T.BANDIT_CAMP, "Bandit Camp", 23, 16, 3)):
        l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = kind, name, x, y, s, s, found
        out.append(l)
        for c in M.get_location_cells(l, n) if found else (): C[c] = 1; R[c] = True  # open rock would find it
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", out); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
    call("ApplySnapshot", (s,)); work(0.01)


load(False); check("3 workers before a vein is found", g("WorkerLimit") == 3, g("WorkerLimit"))
load(True); check("5 once it is found", g("WorkerLimit") == 5, g("WorkerLimit")); vein, camp = 0, 1
check("both places have a label", len(g("WorkLabels")) == 2, (text(vein), text(camp)))

check("no miners, no mana", earned(10) == 0)
spawn(1, cells(vein)[0]); check("a minion does not mine", earned(10) == 0)
spawn(0, cells(vein)[1]); check("one worker: 1 mana a second", earned(10) == 10, text(vein))
spawn(0, cells(vein)[2]); check("two: 2 a second", earned(10) == 20, text(vein))
spawn(0, cells(vein)[3]); check("a third adds nothing", earned(10) == 20, text(vein))
check("never over the top", earned(1000) == round(g("MaxMana"), 2), mana())
check("it never runs out", M.can_workers_mine(L(vein)) and not L(vein).cleared)
call("SendWorkersToDig"); check("digging elsewhere does not pull miners off", not any(g("MonsterMoving")))

clear(); call("OpenMonsterMenu", (cells(camp)[0],))
for i in range(7): set_mana(100); call("BuyMonster", (0,))
check("the shop stops at 5 workers", g("WorkerCount") == 5, g("WorkerCount")); clear(); call("CloseMonsterMenu")

normal, cost = row(), g("ItemCosts")[BAIT]
spawn(1, cells(camp)[0]); work(120); check("a minion does not loot", L(camp).work_done == 0, text(camp))
clear(); spawn(0, cells(camp)[4]); spawn(0, cells(camp)[5]); work(30); check("one worker counts: half in 30 seconds", abs(L(camp).work_done - 30) < 2, text(camp))
check("camp locked until then", not call("CanPlaceAt", (cells(camp)[8] % n, cells(camp)[8] // n)), g("PlaceReason"))
work(31); check("looted in a minute", L(camp).cleared and g("FreeLootBaits") == 1 and len(g("WorkLabels")) == 1)
check("Loot Bait is free and says so", g("ItemCosts")[BAIT] == 0 and "FREE" in row(), row())
snap = call("CaptureSnapshot"); call("SetFreeBaits", (0,)); check("back to normal without it", row() == normal and g("ItemCosts")[BAIT] == cost, (normal, cost))
call("ApplySnapshot", (snap,)); check("still owed after a load", g("FreeLootBaits") == 1 and L(camp).cleared and g("ItemCosts")[BAIT] == 0)
check("every camp square takes an item", all(call("CanPlaceAt", (c % n, c // n)) for c in cells(camp)), g("PlaceReason"))


def place(c):
    if call("StoreDragStart", (BAIT,)): call("TryPlace", (c % n, c // n))
    call("StoreDragEnd"); return g("Placed")[c] == BAIT + 1


set_mana(0); check("placed with no mana", place(cells(camp)[6]) and mana() == 0.0)
check("only once", g("FreeLootBaits") == 0 and g("ItemCosts")[BAIT] == cost and row() == normal, row())
check("the next one is not free", not place(cells(camp)[7]))
set_mana(50); check("and costs the usual", place(cells(camp)[7]) and mana() == 50.0 - cost, mana())
print("VEINTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
