"""In PIE with a dungeon started: snapshot every item type in memory (no save slot), wreck the level, restore, compare."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
old = grid.call_method("CaptureSnapshot"); old.set_editor_property("Locations", []); grid.call_method("ApplySnapshot", (old,))  # no hidden places to dig into
g = grid.get_editor_property
fails = []
n = g("GridSize"); core = n // 2
ALL = ["Items", "MonsterGens", "ManaGens", "BeamTraps", "PlateTraps", "GravTraps", "LootBaits", "SporeGens", "MapTables",
       "LeyConduits", "ManaReservoirs", "SiphonFonts", "MirrorPillars", "DragLattices", "Stairs"]


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("SNAPTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def meshes():
    out = {}
    for a in ALL:
        rows = []
        for i in range(g(a).get_instance_count()):
            t = g(a).get_instance_transform(i, True)
            r = t.rotation.rotator()
            rows.append(tuple(round(v) for v in (t.translation.x, t.translation.y, t.translation.z, r.yaw, t.scale3d.x * 100)))
        out[a] = rows
    return out


cmd(f"dc.dig {core} {core + 5} 4")
names = [str(x) for x in g("ItemNames") if str(x) != "Entrance"]  # breaches only: tmp/test-entrance.py
spots = [(core - 2 + i % 5, core + 3 + i // 5) for i in range(len(names) + 2)]
for nm, (x, y) in zip(names + ["Stair", "Drag Lattice"], spots): cmd(f"dc.place {nm} {x} {y}")
check("all item types placed", sum(1 for p in g("Placed") if p) == len(names) + 2, sum(1 for p in g("Placed") if p))
x, y = spots[names.index("Stair")]; grid.call_method("RotateItemTo", (y * n + x, 1))
before, placed, inst = meshes(), list(g("Placed")), list(g("ItemInst"))
snap = grid.call_method("CaptureSnapshot")
print("SNAPTEST INFO groups", len(snap.get_editor_property("ItemGroups")))
cmd("dc.clear items level")
check("level emptied", not any(meshes().values()))
grid.call_method("ApplySnapshot", (snap,))
after = meshes()
for a in ALL: check(f"{a} restored", after[a] == before[a] and len(after[a]) > 0, f"{len(after[a])} of {len(before[a])}")
check("placement lists restored", list(g("Placed")) == placed and list(g("ItemInst")) == inst)
for s in (0, 1):
    cmd(f"dc.load {s}")
    p = list(g("Placed")); print("SNAPTEST INFO slot", s, "stairs", p.count(17), "lattices", p.count(16), "items", sum(1 for v in p if v))
    check(f"old slot {s} loads", sum(len(v) for v in meshes().values()) == sum(1 for v in p if v))
print("SNAPTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
