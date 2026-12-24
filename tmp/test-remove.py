"""In PIE with a dungeon started: place items and monsters, remove some from the middle, check nothing else moved."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
old = grid.call_method("CaptureSnapshot"); old.set_editor_property("Locations", []); grid.call_method("ApplySnapshot", (old,))  # no hidden places to dig into
g = grid.get_editor_property
fails = []
n = g("GridSize"); core = n // 2
COMP = {1: "MonsterGens", 2: "ManaGens", 3: "BeamTraps", 4: "PlateTraps", 5: "GravTraps", 7: "LootBaits", 10: "SporeGens",
        11: "MapTables", 12: "LeyConduits", 13: "ManaReservoirs", 14: "SiphonFonts", 15: "MirrorPillars", 16: "DragLattices", 17: "Stairs"}


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("REMTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def meshes_match():
    """Every placed cell's instance must sit on that cell, and there must be no spare instances."""
    placed, inst = list(g("Placed")), list(g("ItemInst"))
    used = {}
    size, loc = g("CellSize"), grid.get_actor_location()
    for i, t in enumerate(placed):
        if not t: continue
        name = COMP.get(t, "Items"); comp = g(name)
        used[name] = used.get(name, 0) + 1
        tr = comp.get_instance_transform(inst[i], True)
        if tr is None or abs(tr.translation.x - loc.x - (i % n - (n - 1) / 2) * size) > 2 or abs(tr.translation.y - loc.y - (i // n - (n - 1) / 2) * size) > 2:
            return f"cell {i} type {t} slot {inst[i]} is elsewhere"
    for name in set(COMP.values()) | {"Items"}:
        if g(name).get_instance_count() != used.get(name, 0):
            return f"{name}: {g(name).get_instance_count()} meshes, {used.get(name, 0)} placed"
    return ""


cmd(f"dc.dig {core} {core + 4} 3")
regen, maxmana, labels = g("ManaRegen"), g("MaxMana"), len(g("ItemLabels"))
spots = [(core + dx, core + dy) for dy in (1, 3, 4, 5) for dx in (-1, 0, 1)]
names = ["mana gen", "mana gen", "mana gen", "runaway", "golem", "sentinel", "runaway", "reservoir", "map table", "stair", "lattice", "mana gen"]
for (x, y), nm in zip(spots, names): cmd(f"dc.place {nm} {x} {y}")
count = lambda: sum(1 for p in g("Placed") if p)
check("12 items placed", count() == 12, count()); check("meshes match after placing", not meshes_match(), meshes_match())
check("mana gens and reservoir counted", abs(g("ManaRegen") - regen - 4) < .01 and abs(g("MaxMana") - maxmana - 25) < .01)
label0 = len(g("ItemLabels")) - labels
for k, (i, nm) in enumerate(((1, "middle mana gen"), (3, "first runaway (shares a mesh)"), (7, "reservoir"), (8, "map table"), (9, "stair"))):
    x, y = spots[i]
    grid.call_method("RemoveItemAt", (y * n + x,))
    check(f"remove {nm}", count() == 11 - k and not meshes_match(), meshes_match())
check("mana regen and max undone", abs(g("ManaRegen") - regen - 3) < .01 and abs(g("MaxMana") - maxmana) < .01)
check("mana not above max", g("Mana") <= g("MaxMana") + .01, g("Mana"))
check("map table count undone", g("MapTableCount") == 0 and g("RevealRadius") == 2)
c = count(); grid.call_method("RemoveItemAt", (core * n + core,)); check("removing from an empty cell does nothing", count() == c and not meshes_match())
grid.call_method("RefreshItemLabels")
live = [l for l in g("ItemLabels") if unreal.SystemLibrary.is_valid(l)]
check("one label per item", len(g("ItemLabels")) == len(live) == count(), f"{len(live)} labels, {count()} items, {label0} added when placed")
x, y = spots[1]; cmd(f"dc.place mirror {x} {y}"); check("cell can be reused", count() == c + 1 and not meshes_match(), meshes_match())

ARR = ["MonsterComps", "MonsterOfs", "MonsterPos", "MonsterCell", "MonsterTarget", "MonsterNext", "MonsterMoving", "MonsterManual", "MonsterIdx", "MonsterRandom"]
w0, m0 = g("WorkerCount"), len(g("MonsterIdx"))
for nm in ("orc worker", "undead boss", "spider minion", "fungal worker"): cmd(f"dc.monster {nm} {core} {core + 4}")
kinds = list(g("MonsterIdx")); comps = list(g("MonsterComps"))
check("4 monsters", len(kinds) == m0 + 4 and g("BossSpawned") and g("WorkerCount") == w0 + 2, kinds)
grid.call_method("SelectMonster", (m0 + 2,))
grid.call_method("RemoveMonsterAt", (m0 + 1,))
check("boss gone, others kept", list(g("MonsterIdx")) == kinds[:m0 + 1] + kinds[m0 + 2:] and not g("BossSpawned"), list(g("MonsterIdx")))
check("same bodies kept", list(g("MonsterComps")) == comps[:m0 + 1] + comps[m0 + 2:])
check("selection follows the same monster", g("SelectedMonster") == m0 + 1)
grid.call_method("RemoveMonsterAt", (m0 + 1,)); check("removing the selected one deselects", g("SelectedMonster") == -1)
grid.call_method("RemoveMonsterAt", (m0,)); check("worker count undone", g("WorkerCount") == w0 + 1)
check("all monster lists the same length", len({len(g(a)) for a in ARR}) == 1, [len(g(a)) for a in ARR])
print("REMTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
