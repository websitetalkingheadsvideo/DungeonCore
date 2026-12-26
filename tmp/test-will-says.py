"""In PIE on a Medium dungeon: when a store item is refused, Will says why; a looted camp takes items with nobody in it
(no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T, M = unreal.DungeonLocationType, unreal.DungeonMapLibrary
n = g("GridSize"); fails = []; BAIT = 6


def check(name, ok, detail=""):
    print("WILLTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def L(i): return g("Locations")[i]
def cells(i): return list(M.get_location_cells(L(i), n))
def work(seconds): call("WorkPlaces", (float(seconds),))
def spawn(kind, c): call("DebugSpawnMonster", (kind, c % n, c // n))
def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)
def clear(): cmd("dc.clear monsters level")
hud = g("HUD"); part = hud.get_editor_property; HIDDEN = unreal.SlateVisibility.COLLAPSED
pc = unreal.GameplayStatics.get_player_controller(world, 0)


def drop(c):
    """Drop a Loot Bait on a square the way the mouse does; gives back what Will says."""
    part("WillBox").set_visibility(HIDDEN); call("StoreDragStart", (BAIT,))
    at = grid.get_actor_location() + unreal.Vector((c % n - (n - 1) / 2) * g("CellSize"), (c // n - (n - 1) / 2) * g("CellSize"), 0)
    p = pc.project_world_location_to_screen(at, False); p = p[-1] if isinstance(p, tuple) else p
    call("StoreDragDrop", (p.x, p.y))
    if (g("CursorX"), g("CursorY")) != (c % n, c // n): return f"missed: {g('CursorX')},{g('CursorY')} for {c % n},{c // n}"
    return "" if part("WillBox").get_visibility() == HIDDEN else str(part("Txt_Will").get_text())


def camp_state(cleared):
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed, l.cleared = T.BANDIT_CAMP, "Bandit Camp", core + 3, core - 1, 3, 3, True, cleared
    C = list(g("Cells")); R = list(g("Revealed"))
    for c in list(M.get_location_cells(l, n)) + [core * n + core - x for x in (2, 3, 4)]: C[c] = 1; R[c] = True
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R); s.set_editor_property("Placed", [0] * (n * n))
    call("ApplySnapshot", (s,)); clear(); cmd("dc.mana 100"); return cells(0)


core = n // 2; mid = core * n + core
camp = camp_state(False); w = drop(camp[4]); check("camp not looted yet: says send workers", "Send workers to the Bandit Camp" in w, w)
camp = camp_state(True); w = drop(camp[4]); check("looted and empty: takes the item, Will is quiet", g("Placed")[camp[4]] == BAIT + 1 and w == "", w)
w = drop(camp[4]); check("same square again", "already stands" in w, w)
w = drop(mid - 4); check("tunnel", "tunnel" in w, w)
w = drop(mid); check("core", "core rests" in w, w)
w = drop(mid + 2 - 3 * n); check("rock", "rock" in w or "missed" in w, w)
l = L(0); l.type, l.name, l.cleared = T.VEIN_OF_ORE, "Vein of Ore", False; s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Placed", [0] * (n * n)); call("ApplySnapshot", (s,)); clear()
w = drop(camp[8]); check("a place nobody holds: says send a monster", "Send a monster in to hold the Vein of Ore" in w, w)
box = part("WillBox"); check("he goes away by himself", 0 < part("WillTime") <= 6)
print("WILLTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
