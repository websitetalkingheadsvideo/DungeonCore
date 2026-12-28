"""In PIE on a Medium dungeon: a click on a Monster Generator opens its menu however many monsters stand round it or are selected (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
n = g("GridSize"); fails = []; cell = lambda x, y: y * n + x; GX, GY = 21, 17


def check(name, ok, detail=""):
    print("GENTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def click(x, y): call("CloseMonsterMenu"); call("HandleClick", (x, y)); return g("MenuOpen")


C = list(g("Cells")); R = list(g("Revealed")); P = [0] * (n * n)
for y in range(15, 20):
    for x in range(19, 24): C[cell(x, y)] = 1; R[cell(x, y)] = True
P[cell(GX, GY)] = 1
s = call("CaptureSnapshot"); s.set_editor_property("Locations", []); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R); s.set_editor_property("Placed", P); s.set_editor_property("Mana", 95.0)
call("ApplySnapshot", (s,)); unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level")
s = call("CaptureSnapshot"); s.set_editor_property("Placed", P); call("ApplySnapshot", (s,)); grid.set_actor_tick_enabled(False)
if g("SelectedMonster") >= 0: call("SelectMonster", (g("SelectedMonster"),))

check("a click opens the menu", click(GX, GY) and g("MenuCell") == cell(GX, GY), g("Placed")[cell(GX, GY)])
for i in range(8): call("DebugSpawnMonster", (1, GX, GY))
check("8 monsters made", len(g("MonsterIdx")) == 8, len(g("MonsterIdx")))
check("it still opens with 8 monsters about", click(GX, GY))
call("CloseMonsterMenu"); call("SelectMonster", (7,)); check("one is selected", g("SelectedMonster") == 7)
check("it opens with a monster selected", click(GX, GY)); check("the monster stays selected and is not sent off", g("SelectedMonster") == 7 and not g("MonsterManual")[7])
call("CloseMonsterMenu"); s = call("CaptureSnapshot"); s.set_editor_property("Mana", 95.0); call("ApplySnapshot", (s,)); call("OpenMonsterMenu", (cell(GX, GY),)); call("BuyMonster", (1,)); check("and it makes a ninth", len(g("MonsterIdx")) == 9 and not g("MenuOpen"), len(g("MonsterIdx")))
if g("SelectedMonster") != 0: call("SelectMonster", (0,))
call("OrderMove", (19, 19)); check("moving a selected monster still works", g("MonsterTarget")[0] == cell(19, 19) and not g("MenuOpen"))
unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level"); grid.set_actor_tick_enabled(True)
print("GENTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
