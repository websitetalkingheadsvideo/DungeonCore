"""In PIE on a Medium dungeon: workers with a job swing at the nearest wall and stop when it is done (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T, M = unreal.DungeonLocationType, unreal.DungeonMapLibrary
n = g("GridSize"); fails = []; BAIT = 6


def check(name, ok, detail=""):
    print("SWINGTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def L(i): return g("Locations")[i]
def cells(i): return list(M.get_location_cells(L(i), n))
def work(seconds): call("WorkPlaces", (float(seconds),))
def people(*who):
    """Puts monsters (kind, square) in the dungeon through a save, which is the only way to choose their squares."""
    s = call("CaptureSnapshot"); C = [c for _, c in who]; m = len(who); s.set_editor_property("MonsterIdx", [k for k, _ in who]); s.set_editor_property("MonsterRandom", [0] * m)
    for k in ("MonsterCell", "MonsterTarget", "MonsterNext"): s.set_editor_property(k, C)
    s.set_editor_property("MonsterManual", [False] * m); s.set_editor_property("MonsterMoving", [False] * m); s.set_editor_property("MonsterOfs", [unreal.Vector(0, 0, 0)] * m)
    s.set_editor_property("MonsterPos", [unreal.Vector((c % n - (n - 1) / 2) * 300, (c // n - (n - 1) / 2) * 300, 0) for c in C]); call("ApplySnapshot", (s,)); work(0.01)
def clear(): unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level")
def clip(i): return g("MonsterComps")[i].get_anim_instance().get_animation_asset().get_name()
def tick(seconds, step=0.1):
    for _ in range(int(seconds / step)): call("ShowWorkers", (step,))
def off(c, i): p = g("MonsterPos")[i]; return round(p.x - (c % n - (n - 1) / 2) * 300), round(p.y - (c // n - (n - 1) / 2) * 300)


def load(kind, name):
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = kind, name, 21, 15, 3, 5, True
    C = list(g("Cells")); R = list(g("Revealed"))
    for c in M.get_location_cells(l, n): C[c] = 1; R[c] = True
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
    call("ApplySnapshot", (s,)); clear(); work(0.01)


grid.set_actor_tick_enabled(False); load(T.DARK_CATHEDRAL, "Dark Cathedral"); K = cells(0); edge, middle = K[6], K[7]  # beside the wall on -X, and the middle of the room
people((0, edge), (0, middle), (0, K[8]), (1, K[3])); was = [clip(i) for i in range(4)]; tick(2)
sides = list(unreal.DungeonWorkerLibrary.get_work_sides(g("Locations"), g("Cells"), g("MonsterCell"), g("MonsterIdx"), g("MonsterMoving"), n)); check("two work, the third and the minion do not", sides == [2, 4, -1, -1], sides)
check("the one by the wall steps up to it", off(edge, 0)[0] == -74, off(edge, 0)); yaw = g("MonsterComps")[0].get_relative_rotation() if hasattr(g("MonsterComps")[0], "get_relative_rotation") else g("MonsterComps")[0].get_world_rotation()
check("and faces it", abs(abs(yaw.yaw) - 90) < 1, yaw.yaw); check("and swings", "Mine" in clip(0), clip(0)); check("no wall near: digs at the floor", clip(1).endswith("MineFloor"), clip(1))
check("the others stand idle", clip(2) == was[2] and clip(3) == was[3], (clip(2), clip(3)))
work(601); tick(0.3); check("job done: back to idle", L(0).cleared and clip(0) == was[0] and clip(1) == was[1], (clip(0), clip(1)))
load(T.VEIN_OF_ORE, "Vein of Ore"); people((0, edge)); tick(2); check("miners swing too", "Mine" in clip(0), clip(0))
call("EnsureWalking", (0,)); tick(1); check("a walking worker is left alone", clip(0).endswith("_Walk"), clip(0))
grid.set_actor_tick_enabled(True); clear()
print("SWINGTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
