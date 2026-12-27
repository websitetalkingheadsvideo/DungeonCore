"""In PIE on a Medium dungeon: spiders standing round an Underground Lake, for a look (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
n = g("GridSize"); mid = lambda c: unreal.Vector((c % n - (n - 1) / 2) * 300, (c // n - (n - 1) / 2) * 300, 0)
l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = unreal.DungeonLocationType.UNDERGROUND_LAKE, "Underground Lake", 21, 15, 3, 3, True
C = list(g("Cells")); R = list(g("Revealed")); K = list(unreal.DungeonMapLibrary.get_location_cells(l, n))
for c in K:
    C[c] = 1
    for dy in range(-1, 2):
        for dx in range(-1, 2): R[c + dy * n + dx] = True
s = call("CaptureSnapshot"); W = [K[i] for i in (0, 1, 3, 4, 5, 7)]; m = len(W)
s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R); s.set_editor_property("FamilyIndex", 3)
s.set_editor_property("MonsterIdx", [12, 12, 13, 13, 14, 13]); s.set_editor_property("MonsterRandom", [0] * m)
for k in ("MonsterCell", "MonsterTarget", "MonsterNext"): s.set_editor_property(k, W)
s.set_editor_property("MonsterManual", [False] * m); s.set_editor_property("MonsterMoving", [False] * m)
o = [unreal.Vector(20, 20, 0), unreal.Vector(-20, 20, 0)] * 3; s.set_editor_property("MonsterOfs", o); s.set_editor_property("MonsterPos", [mid(c) + p for c, p in zip(W, o)])
s.set_editor_property("CamPivot", mid(K[4])); s.set_editor_property("CamDist", 700.0); call("ApplySnapshot", (s,)); print("SHOWN")
