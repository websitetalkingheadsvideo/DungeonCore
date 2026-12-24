"""In PIE after test-entrance-door.py: Entrance lanterns take a soft version of each theme's lamp color. THEME = the one to leave on."""
import unreal
THEME = 0
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g = grid.get_editor_property
WANT = [(1, .78, .45), (1, .665, .325), (.675, .95, .6), (.6, .9, .775)]
fails = []


def seen():
    lamps = [l.get_light_color() for l in g("EntranceLamps")]
    glass = [d.get_material(1).get_vector_parameter_value("GlowColor") for d in g("EntranceDoors")]
    return lamps, glass


def near(c, w): return all(abs(a - b) < .02 for a, b in zip((c.r, c.g, c.b), w))


for i in [t for t in range(4) if t != THEME] + [THEME]:
    unreal.SystemLibrary.execute_console_command(world, f"dc.theme {i}")
    lamps, glass = seen()
    ok = lamps and glass and all(near(c, WANT[i]) for c in lamps + glass)
    print("THEMETEST", "PASS" if ok else "FAIL", i, len(lamps), len(glass), lamps[0], glass[0])
    if not ok: fails.append(i)
snap = grid.call_method("CaptureSnapshot"); grid.call_method("ApplySnapshot", (snap,)); lamps, glass = seen()
if not all(near(c, WANT[THEME]) for c in lamps + glass): fails.append("load")
print("THEMETEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
