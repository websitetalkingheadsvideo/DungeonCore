"""In PIE on a Medium dungeon: a place's floating label must not count as furniture (no save slot is written).
The vein label used to block the vein's own empty squares."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T, M = unreal.DungeonLocationType, unreal.DungeonMapLibrary
n = g("GridSize"); out = []; C = list(g("Cells")); R = list(g("Revealed")); fails = []
for kind, name, x, y, sx, sy in ((T.WATERFALL_ENTRANCE, "Waterfall Entrance", 29, 15, 2, 1), (T.BANDIT_CAMP, "Bandit Camp", 28, 17, 3, 3), (T.VEIN_OF_ORE, "Vein of Ore", 9, 9, 2, 2)):
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = kind, name, x, y, sx, sy, True
    out.append(l)
    for c in M.get_location_cells(l, n): C[c] = 1; R[c] = True
s = call("CaptureSnapshot"); s.set_editor_property("Locations", out); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R); call("ApplySnapshot", (s,)); call("WorkPlaces", (0.01,))
half = (n - 1) / 2; o = grid.get_actor_location()
for l in out[2:]:
    cells = list(M.get_location_cells(l, n)); call("DebugSpawnMonster", (1, cells[0] % n, cells[0] // n))
    for c in cells:
        call("CheckPlaceRules", (c,)); why = g("PlaceReason")
        def on(p):
            b, e, _ = unreal.SystemLibrary.get_component_bounds(p); s_ = g("CellSize")
            return abs(b.x - o.x - (c % n - half) * s_) < e.x + 60 and abs(b.y - o.y - (c // n - half) * s_) < e.y + 60 and b.z + e.z > 15
        solid = [p for p in g("DressParts") if on(p) and not isinstance(p, unreal.TextRenderComponent)]; label = [p for p in g("DressParts") if on(p) and isinstance(p, unreal.TextRenderComponent)]
        ok = bool(why) == bool(solid)
        print("LABELTEST", "PASS" if ok else "FAIL", l.name, (c % n, c // n), repr(why), "solid", len(solid), "label", len(label))
        if not ok: fails.append(c)
print("LABELTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
