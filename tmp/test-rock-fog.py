"""In PIE with a dungeon started: the mountain is hidden until dug near, clears and comes back with the fog commands, and old saves load hidden."""
import time
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
old = grid.call_method("CaptureSnapshot"); old.set_editor_property("Locations", []); grid.call_method("ApplySnapshot", (old,))  # no hidden places to dig into
g = grid.get_editor_property
fails = []


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("RFTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def seen():
    m, r = list(g("Mountain")), list(g("Revealed"))
    return sum(1 for a, b in zip(m, r) if a and b)


def right():
    """Mountain squares revealed are exactly those within reveal range of something dug."""
    n, rad = g("GridSize"), g("RevealRadius")
    m, r, c = list(g("Mountain")), list(g("Revealed")), list(g("Cells"))
    want = set()
    for i, v in enumerate(c):
        if v:
            for dy in range(-rad, rad + 1):
                for dx in range(-rad, rad + 1):
                    x, y = i % n + dx, i // n + dy
                    if dx * dx + dy * dy <= rad * rad and 0 <= x < n and 0 <= y < n and m[y * n + x]: want.add(y * n + x)
    return want == {i for i in range(n * n) if m[i] and r[i]}


n = g("GridSize"); core = n // 2
check("mountain hidden at the start", seen() == 0, seen())
over = [g(k).get_editor_property("overlay_material") for k in ("RockISM", "MountainISM")]
check("fog is on the rocks and blocks", all(over) and over[0] == over[1])
check("floor fog still its own", g("Fog").get_material(0) == g("FogMID"))
x = core - 2
while not g("Mountain")[core * n + x]:
    cmd(f"dc.dig {x} {core}"); x -= 1
a = seen(); check("digging to it uncovers part", 0 < a < 60 and right(), a)
snap = grid.call_method("CaptureSnapshot")
cmd("fog_clear"); check("fog_clear shows all of it", seen() == sum(1 for m in g("Mountain") if m))
cmd("fog_reset"); check("fog_reset puts it back", seen() == a and right(), seen())
for s in (0, 1):
    cmd(f"dc.load {s}"); check(f"slot {s} loads hidden except near digging", right(), seen())
    check("fog fitted to that map", g("RockISM").get_editor_property("overlay_material") is not None)
grid.call_method("ApplySnapshot", (snap,)); check("comes back on load", seen() == a and right(), seen())
t = time.time(); grid.call_method("UpdateFogMask"); print("RFTEST INFO fog redraw ms", round((time.time() - t) * 1000))
print("RFTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
