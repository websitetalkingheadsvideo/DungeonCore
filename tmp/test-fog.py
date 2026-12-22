"""In PIE with a dungeon started: check fog_clear / fog_reset change the state, the painted mask and nothing else."""
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g = lambda n: grid.get_editor_property(n)


def state():
    side = g("GridSize")
    rev = list(g("Revealed"))
    px = [unreal.RenderingLibrary.read_render_target_pixel(world, g("FogRT"), i % side, i // side).r > 127
          for i in range(side * side)]
    return rev, px, list(g("Cells"))


def show(tag, s):
    print("FOGTEST", tag, "revealed", sum(s[0]), "of", len(s[0]), "| white pixels", sum(s[1]),
          "| mask matches state", s[0] == s[1])


def cmd(c):
    unreal.SystemLibrary.execute_console_command(world, c)


start = state(); show("start", start)
cmd("fog_clear"); a = state(); show("fog_clear", a)
grid.call_method("UpdateFogMask"); b = state(); show("after a repaint", b)
cmd("fog_reset"); c = state(); show("fog_reset", c)
print("FOGTEST reset equals start:", c[0] == start[0], "| cells untouched:", a[2] == start[2] == c[2])
cmd("dc.fog.clear"); show("dc.fog.clear", state())
