"""In PIE: load slots 1 and 0 (read only); check map size, mountain, core and lamp records."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g = grid.get_editor_property


def show(tag):
    n = g("GridSize")
    m, c = list(g("Mountain")), list(g("Cells"))
    w, cx, cy, dx, dy = (list(g(k)) for k in ("LampWall", "LampCX", "LampCY", "LampDX", "LampDY"))
    lamps = sum(1 for i in range(len(w)) if w[i] != (cy[i] + dy[i]) * n + cx[i] + dx[i])
    buried = sum(1 for i in range(min(len(m), len(c))) if m[i] and c[i])
    rock, floor = g("Rock").get_instance_count(), g("Floor").get_instance_count()
    ok = (len(m) == len(c) == n * n and g("CoreCell") == (n // 2) * n + n // 2
          and c[g("CoreCell")] and not buried and not lamps and sum(m) + rock + floor == n * n)
    print("LOADCHK", "PASS" if ok else "FAIL", tag, "side", n, "mountain", len(m), "mountains", sum(m), "rock", rock,
          "floor", floor, "open", sum(1 for v in c if v), "core", g("CoreCell"), "buried", buried, "bad lamps", lamps)


show("start")
for s in (1, 0, 1, 0):
    unreal.SystemLibrary.execute_console_command(world, f"dc.load {s}")
    show(f"slot {s}")
unreal.SystemLibrary.execute_console_command(world, "dc.load 2")
