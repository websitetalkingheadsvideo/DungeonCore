"""In PIE on a Medium dungeon: hidden places hint in the fog beside them, never on them (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T, M = unreal.DungeonLocationType, unreal.DungeonMapLibrary
n = g("GridSize"); fails = []


def check(name, ok, detail=""):
    print("HINTTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)
def hints(): return [(round(h.x), round(h.y), round(h.z, 2)) for h in M.get_fog_hints(g("Locations"), g("Revealed"), n)]
def px(x, y): c = unreal.RenderingLibrary.read_render_target_pixel(world, g("FogRT"), x, y); return (c.r, c.g, c.b)


def hide(*spots):
    out = []
    for kind, name, x, y, sx, sy in spots:
        l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = kind, name, x, y, sx, sy, False; out.append(l)
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", out); call("ApplySnapshot", (s,))


# Clear ground at the start reaches x 14-20 and y 14-20 around the core.
hide((T.VEIN_OF_ORE, "Vein of Ore", 24, 17, 2, 2), (T.BANDIT_CAMP, "Bandit Camp", 16, 5, 3, 3), (T.INFESTED_CAVE, "Infested Cave", 4, 27, 3, 3))
H = hints(); print("HINTTEST note", H)
check("near and middling hint, far does not", len(H) == 2, H)
check("beside the place, facing the dungeon", H[0][:2] == (23, 17) and H[1][1] == 8 and 16 <= H[1][0] <= 18, H)
check("stronger when nearer", H[0][2] > H[1][2] >= 0.3, H)
vein, camp = H
check("drawn in the fog's blue only", px(*vein[:2])[2] > px(*camp[:2])[2] > 20 and px(*vein[:2])[:2] == (0, 0), (px(*vein[:2]), px(*camp[:2])))
check("clear ground and far fog have none", px(17, 17) == (255, 255, 0) and px(5, 26) == (0, 0, 0), (px(17, 17), px(5, 26)))
check("nothing is found or opened by it", not any(l.revealed for l in g("Locations")))
cmd("dc.dig 17 15"); cmd("dc.dig 17 14"); cmd("dc.dig 17 13"); H2 = hints()
check("digging closer makes it clearer", H2[1][2] > camp[2] and px(*H2[1][:2])[2] > px(*camp[:2])[2] - 1, (camp, H2))
for y in (12, 11, 10, 9): cmd(f"dc.dig 17 {y}")
last = hints()[1]; inside = 16 <= last[0] <= 18 and 5 <= last[1] <= 7
check("still there one square away, in the fog beside it", not g("Locations")[1].revealed and not g("Revealed")[last[1] * n + last[0]] and not inside
      and abs(last[0] - 17) <= 3 and abs(last[1] - 6) <= 3 and last[2] == 1.0 and px(*last[:2])[2] > 200, (last, px(*last[:2])))
b = px(*vein[:2]); call("UpdateFogMask"); call("UpdateFogMask"); check("redrawing does not build it up", px(*vein[:2]) == b)
for x in range(19, 24): cmd(f"dc.dig {x} 17")
check("gone once found", g("Locations")[0].revealed and len(hints()) == 1, hints())
s = call("CaptureSnapshot"); call("ApplySnapshot", (s,)); check("back after a load", len(hints()) == 1 and px(*hints()[0][:2])[2] > 20)
print("HINTTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
