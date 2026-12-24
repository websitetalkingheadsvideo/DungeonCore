"""In PIE: dig to the mountain four ways, check breaches, mouths and mesh counts, then loads (slots are only read)."""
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
    print("CAVE", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def comps(mesh):
    return [c for c in grid.get_components_by_class(unreal.InstancedStaticMeshComponent)
            if c.get_editor_property("static_mesh") and c.get_editor_property("static_mesh").get_name() == mesh]


def expected():
    n, m, c = g("GridSize"), list(g("Mountain")), list(g("Cells"))
    out = set()
    for i, v in enumerate(c):
        if v and not m[i]:
            sx = -1 if i % n < n // 2 else 1
            sy = -n if i // n < n // 2 else n
            if m[i + sx] or m[i + sy]: out.add(i)
    return out


n = g("GridSize"); core = n // 2
mtn, rock = g("MountainISM").get_instance_count(), g("RockISM").get_instance_count()
check("no breach at the start", len(g("BreachCells")) == 0, f"{mtn} blocks, {rock} rocks")
times = []
for dx, dy in ((-1, 0), (0, 1), (1, 0), (0, -1)):
    x, y = core + 2 * dx, core + 2 * dy
    before = len(g("BreachCells"))
    while not g("Mountain")[y * n + x]:
        t = time.time(); cmd(f"dc.dig {x} {y}"); times.append(time.time() - t)
        x, y = x + dx, y + dy
    check(f"tunnel {dx},{dy} breaks through", len(g("BreachCells")) > before, [(b % n, b // n) for b in g("BreachCells")][before:])
check("breach list is right", set(g("BreachCells")) == expected())
k = len(g("BreachCells")); blocks = g("MountainISM").get_instance_count() - k  # one floor slab per mouth
check("each mouth opens one block", blocks == mtn - k, f"{mtn} -> {blocks}")
check("two rocks per block, one each side of a mouth", g("RockISM").get_instance_count() == 2 * blocks + 2 * k, g("RockISM").get_instance_count())
times.sort(); print("CAVE INFO dig ms: typical", round(times[len(times) // 2] * 1000), "slowest", [round(t * 1000) for t in times[-5:]])
t = time.time(); grid.call_method("Rebuild"); print("CAVE INFO rebuild ms", round((time.time() - t) * 1000))
t = time.time(); grid.call_method("RefreshBreaches"); print("CAVE INFO breach check ms", round((time.time() - t) * 1000))
t = time.time(); grid.call_method("BuildMountainEdge"); print("CAVE INFO edge ms", round((time.time() - t) * 1000))
t = time.time(); grid.call_method("UpdateFogMask"); print("CAVE INFO fog ms", round((time.time() - t) * 1000))
check("one mountain and one rock mesh", len(comps("SM_EntranceRockCliff4")) == 1)
print("CAVE RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
