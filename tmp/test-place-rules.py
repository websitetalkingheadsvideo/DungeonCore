"""In PIE on a Medium dungeon: store items inside found places obey the three rules (no save slot is written).
Cleared first; one of your monsters inside; never on the crystals, altar, benches and so on."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T = unreal.DungeonLocationType
SPOTS = [(T.UNDERGROUND_LAKE, 9, 9, 3, 3), (T.UNDERGROUND_LAKE_ISLAND, 16, 9, 3, 3), (T.VEIN_OF_ORE, 23, 10, 2, 2), (T.DARK_CATHEDRAL, 9, 15, 3, 5),
         (T.BANDIT_CAMP, 23, 16, 3, 3), (T.INFESTED_CAVE, 12, 23, 3, 3), (T.WATERFALL_ENTRANCE, 17, 28, 1, 2)]
LOCKED = {T.UNDERGROUND_LAKE, T.UNDERGROUND_LAKE_ISLAND, T.BANDIT_CAMP, T.INFESTED_CAVE, T.DARK_CATHEDRAL}
n = g("GridSize"); core = n // 2; fails = []


def check(name, ok, detail=""):
    print("RULETEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)
def free(cells): return sum(bool(can(c)) for c in cells)
def can(c): return call("CanPlaceAt", (c % n, c // n))
def pick(i): call("StoreDragStart", (i,))


C = list(g("Cells")); R = list(g("Revealed")); out = []
for kind, x, y, sx, sy in SPOTS:
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = kind, str(kind).split(".")[-1].split(":")[0], x, y, sx, sy, True
    out.append(l)
    for c in unreal.DungeonMapLibrary.get_location_cells(l, n): C[c] = 1; R[c] = True
s = call("CaptureSnapshot"); s.set_editor_property("Locations", out); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
call("ApplySnapshot", (s,)); cmd("dc.mana 100")
place = {l.type: list(unreal.DungeonMapLibrary.get_location_cells(l, n)) for l in out}

check("ordinary rooms still take items", any(can(c) for c in range(n * n) if g("RoomId")[c] > 0 and not any(c in v for v in place.values())))
for k, cells in place.items(): check(f"{k} takes nothing when just found", free(cells) == 0, g("PlaceReason"))
for k, cells in place.items():
    before = len(g("MonsterCell"))
    call("DebugSpawnMonster", (0, cells[0] % n, cells[0] // n))
    inside = [c for c in g("MonsterCell")[before:] if c in cells]
    if not inside: check(f"a monster is in {k}", False, list(g("MonsterCell"))[before:]); continue
    ok = [c for c in cells if can(c)]
    if k in LOCKED: check(f"{k} stays locked until cleared", not ok, g("PlaceReason"))
    elif k == T.WATERFALL_ENTRANCE:
        door = next(c for c in cells if c in g("BreachCells")); pick(17)
        check("an Entrance fits once the waterfall is held", can(door)); pick(1)
    else: check(f"{k} has free squares and taken ones", 0 < len(ok) < len(cells), [(c % n, c // n) for c in ok])
call("StoreDragEnd")

vein = place[T.VEIN_OF_ORE]; bad = next((c for c in vein if not can(c)), None); good = next((c for c in vein if can(c)), None)
mana = g("Mana")
if bad is not None and good is not None:
    pick(1); call("TryPlace", (bad % n, bad // n))
    check("dropping on the crystals does nothing, says why and costs nothing", g("Placed")[bad] == 0 and abs(g("Mana") - mana) < 1 and "part of" in g("StatusMsg"), g("StatusMsg"))
    cmd("dc.mana 100")
    pick(1); call("TryPlace", (good % n, good // n))
    check("a free square in the vein takes an item", g("Placed")[good] > 0, g("Placed")[good])
call("StoreDragEnd")
print("RULETEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
