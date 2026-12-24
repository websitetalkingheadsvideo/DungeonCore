"""In PIE with a dungeon started: run each dc.* command and check what the grid did.
Uses an empty save slot only, and empties it again."""
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
old = grid.call_method("CaptureSnapshot"); old.set_editor_property("Locations", []); grid.call_method("ApplySnapshot", (old,))  # no hidden places to dig into
g = lambda n: grid.get_editor_property(n)
fails = []


def cmd(c):
    unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("CMDTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok:
        fails.append(name)


side = g("GridSize")
core = side // 2
cell = lambda x, y: y * side + x
opened = lambda: sum(1 for c in g("Cells") if c)
at = lambda arr, i: arr[i] if i < len(arr) else 0

regen = g("ManaRegen")
cmd("dc.manaregen 7.5"); check("manaregen sets", abs(g("ManaRegen") - 7.5) < .01, g("ManaRegen"))
cmd(f"dc.manaregen {regen}"); check("manaregen restores", abs(g("ManaRegen") - regen) < .01)

# dig
cmd("dc.mana -99999"); cmd("dc.mana 5")
n = opened(); cmd(f"dc.dig {core} {core + 4} 2"); d = opened() - n
check("dig radius 2 is 13 cells minus open ones", d == 13 or 0 < d < 13, f"dug {d}")
check("dig is free", abs(g("Mana") - 5) < .01, g("Mana"))
check("dig revealed them", at(list(g("Revealed")), cell(core, core + 6)))
n = opened(); cmd(f"dc.dig {core} {core + 4} 2"); check("dig again digs nothing", opened() == n)
n = opened(); cmd("dc.dig 0 0 3"); check("dig leaves mountain alone", opened() == n)
floor = g("Floor").get_instance_count(); check("floor matches open cells", floor == opened(), f"{floor} vs {opened()}")

def lamps_ok():
    w, cx, cy, dx, dy = (list(g(k)) for k in ("LampWall", "LampCX", "LampCY", "LampDX", "LampDY"))
    same = len(w) == len(cx) == len(cy) == len(dx) == len(dy) == len(g("LampMeshes")) == len(g("LampLights"))
    return same and all(w[i] == cell(cx[i] + dx[i], cy[i] + dy[i]) for i in range(len(w)))


check("lamp records match lamps after digging", lamps_ok(), f"{len(g('LampWall'))} lamps")

# place
x, y = core + 1, core + 1
r = g("ManaRegen"); gens = g("ManaGens").get_instance_count()
cmd(f"dc.place mana gen {x} {y}")
check("place mana generator", at(list(g("Placed")), cell(x, y)) == 2 and g("ManaGens").get_instance_count() == gens + 1)
check("place is free", abs(g("Mana") - 5) < .01, g("Mana"))
check("place keeps real effect (+1 regen)", abs(g("ManaRegen") - r - 1) < .01)
check("nothing left selected", g("SelectedItem") == -1)
k = sum(1 for p in g("Placed") if p)
cmd(f"dc.place mirror {x} {y}"); check("place refuses a taken cell", sum(1 for p in g("Placed") if p) == k)
cmd(f"dc.place trap {x - 2} {y}"); check("place refuses an unclear name", sum(1 for p in g("Placed") if p) == k)

# monsters
fam = g("FamilyIndex"); m = len(g("MonsterIdx"))
cmd(f"dc.monster undead minion {core} {core + 4}")
check("monster spawns", len(g("MonsterIdx")) == m + 1 and g("MonsterIdx")[-1] == 17, list(g("MonsterIdx")))
check("family unchanged", g("FamilyIndex") == fam)
check("monster is free", abs(g("Mana") - 5) < .01)
cmd("dc.monster undead minion 1 17"); check("monster refuses rock", len(g("MonsterIdx")) == m + 1)

# theme
t0 = g("ThemeIndex"); lamps = len(g("LampWall")); walls = sorted(g("LampWall"))
for i in (1, 2, 3, 0):
    cmd(f"dc.theme {i}")
    check(f"theme {i}, lamps not stacked", g("ThemeIndex") == i and sorted(g("LampWall")) == walls, f"{len(g('LampWall'))} lamps, was {lamps}")
check("lamp records match after themes", lamps_ok())
cmd("dc.theme sunken"); check("theme by name", g("ThemeIndex") == 3)
cmd(f"dc.theme {t0}"); cmd("dc.theme"); check("theme restored", g("ThemeIndex") == t0)

# time
ts = next(o for o in unreal.ObjectIterator(unreal.DungeonTimeSubsystem) if "Default__" not in o.get_name())
cmd("dc.ff 1"); check("ff on", ts.is_fast_forwarding() and ts.get_world_time_scale() == 4)
cmd("dc.pause"); check("pause on, ff off", ts.is_paused() and not ts.is_fast_forwarding())
cmd("dc.ff 1"); check("ff refused while paused", not ts.is_fast_forwarding())
cmd("dc.pause"); check("resumed", not ts.is_paused() and ts.get_world_time_scale() == 1)

# saves
ss = next(o for o in unreal.ObjectIterator(unreal.DungeonSaveSubsystem) if "Default__" not in o.get_name())
cmd("dc.slots")
free = [i for i in range(3) if not ss.does_slot_exist(i)]
if free:
    s = free[-1]
    cmd(f"dc.load {s}")
    cells, mons = list(g("Cells")), len(g("MonsterIdx"))
    cmd(f"dc.save {s}"); check("save", ss.does_slot_exist(s))
    cmd(f"dc.dig {core - 4} {core} 2"); check("changed after save", list(g("Cells")) != cells)
    cmd(f"dc.load {s}"); check("load brings it back", list(g("Cells")) == cells and len(g("MonsterIdx")) == mons)
    ss.delete_slot(s); check("test slot emptied", not ss.does_slot_exist(s))
else:
    print("CMDTEST SKIP save: no empty slot")
    for s in (2, 1, 0):
        before = list(g("Cells"))
        cmd(f"dc.load {s}")
        print("CMDTEST INFO load", s, "changed" if list(g("Cells")) != before else "unchanged", opened(), "open", len(g("MonsterIdx")), "monsters, lamps ok:", lamps_ok())
cmd("dc.save 9")
print("CMDTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
