"""In PIE with a dungeon started: buy, stack, remove, save and reload Mana Reservoirs (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g = grid.get_editor_property
fails = []
n = g("GridSize"); core = n // 2


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("RESTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def buy(x, y):
    """What dropping the store row on a square does."""
    grid.call_method("StoreDragStart", (12,)); grid.call_method("TryPlace", (x, y))


base = g("MaxMana"); cmd("dc.mana 1000")
check("mana stops at the limit", g("Mana") == base, base)
buy(core + 1, core + 1)
check("one adds 25", g("MaxMana") == base + 25, g("MaxMana"))
check("costs 35", abs(g("Mana") - (base - 35)) < .01, g("Mana"))
cmd(f"dc.place mana reservoir {core - 1} {core - 1}")
check("two add 50", g("MaxMana") == base + 50, g("MaxMana"))
cmd("dc.mana 1000"); check("mana fills past the old limit", g("Mana") == base + 50, g("Mana"))
snap = grid.call_method("CaptureSnapshot")
cmd(f"dc.clear items {core + 1} {core + 1}")
check("removing one takes 25 back", g("MaxMana") == base + 25 and g("Mana") == base + 25, (g("Mana"), g("MaxMana")))
cmd("dc.clear items level"); check("removing all goes back to the start", g("MaxMana") == base and g("Mana") == base, (g("Mana"), g("MaxMana")))
grid.call_method("ApplySnapshot", (snap,))
check("comes back on load", g("MaxMana") == base + 50 and g("Mana") == base + 50 and g("ManaReservoirs").get_instance_count() == 2, (g("Mana"), g("MaxMana")))
cmd("dc.mana -30")
print("RESTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
