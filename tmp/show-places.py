"""In PIE on a Medium dungeon: open one of each hidden place around the core, for a look (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
T = unreal.DungeonLocationType
SPOTS = [(T.UNDERGROUND_LAKE, 9, 9, 3, 3), (T.UNDERGROUND_LAKE_ISLAND, 16, 9, 3, 3), (T.VEIN_OF_ORE, 23, 10, 2, 2), (T.DARK_CATHEDRAL, 9, 15, 3, 5),
         (T.BANDIT_CAMP, 23, 16, 3, 3), (T.INFESTED_CAVE, 12, 23, 3, 3), (T.WATERFALL_ENTRANCE, 17, 28, 1, 2)]
n = g("GridSize"); C = list(g("Cells")); R = list(g("Revealed")); out = []
for kind, x, y, sx, sy in SPOTS:
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = kind, str(kind), x, y, sx, sy, True
    out.append(l)
    for c in unreal.DungeonMapLibrary.get_location_cells(l, n):
        C[c] = 1
        for dy in range(-2, 3):
            for dx in range(-2, 3): R[c + dy * n + dx] = True
s = call("CaptureSnapshot"); s.set_editor_property("Locations", out); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
call("ApplySnapshot", (s,))
print("SHOWN", len(g("DressParts")), "parts")
