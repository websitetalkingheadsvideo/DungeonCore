"""In PIE with a dungeon started: dc.clear in all its forms, then turn dc.debug.grid on (left on for a screenshot)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
old = grid.call_method("CaptureSnapshot"); old.set_editor_property("Locations", []); grid.call_method("ApplySnapshot", (old,))  # no hidden places to dig into
g = grid.get_editor_property
fails = []
n = g("GridSize"); core = n // 2


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("CLRTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


items = lambda: sum(1 for p in g("Placed") if p)
mons = lambda: len(g("MonsterIdx"))


def fill():
    for i, nm in enumerate(("mana gen", "stair", "golem")): cmd(f"dc.place {nm} {core - 1 + i} {core + 5}")
    cmd(f"dc.place reservoir {core + 1} {core + 1}")
    for nm in ("orc worker", "undead boss"): cmd(f"dc.monster {nm} {core} {core + 5}")


cmd(f"dc.dig {core} {core + 4} 3")
base = (g("ManaRegen"), g("MaxMana"), g("WorkerCount"))
opened = sum(1 for c in g("Cells") if c)
fill(); check("filled", (items(), mons()) == (4, 2), (items(), mons()))
cmd(f"dc.clear {core} {core + 5}"); check("one tile", items() == 3, (items(), mons(), [(c % n, c // n) for c in g("MonsterCell")]))
cmd(f"dc.clear items {core} {core + 5} 1"); check("items in a radius", items() == 1, items())
cmd("dc.clear level"); check("whole level", (items(), mons()) == (0, 0), (items(), mons()))
check("bonuses undone", (g("ManaRegen"), g("MaxMana"), g("WorkerCount")) == base and not g("BossSpawned"))
fill(); cmd("dc.clear monsters level"); check("monsters only", (items(), mons()) == (4, 0), (items(), mons()))
cmd("dc.monster orc worker %d %d" % (core, core + 5)); cmd("dc.clear items level"); check("items only", (items(), mons()) == (0, 1), (items(), mons()))
fill(); k = (items(), mons())
cmd("dc.clear bananas"); cmd("dc.clear level 3"); cmd("dc.clear 1 2 3 4"); check("bad input removes nothing", (items(), mons()) == k)
check("digging untouched", sum(1 for c in g("Cells") if c) == opened)
check("one label per item", len(g("ItemLabels")) == items(), (len(g("ItemLabels")), items()))
cmd("dc.debug.grid 1")
print("CLRTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
