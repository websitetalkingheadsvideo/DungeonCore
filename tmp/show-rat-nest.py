"""In PIE on a Medium dungeon: a found Rat Nest, a room with generators, and rats about to raid, for a look (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
n = g("GridSize"); core = n // 2; cell = lambda x, y: y * n + x
l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed, l.rat_rest = unreal.DungeonLocationType.RAT_NEST, "Rat Nest", 16, 9, 3, 3, True, 60.0
C = list(g("Cells")); R = list(g("Revealed"))
for c in list(unreal.DungeonMapLibrary.get_location_cells(l, n)) + [cell(17, y) for y in range(12, core)] + [cell(18, 13)] + [cell(x, y) for x in range(19, 22) for y in range(12, 15)]:
    C[c] = 1
    for dy in range(-2, 3):
        for dx in range(-2, 3): R[c + dy * n + dx] = True
s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R); s.set_editor_property("Mana", 25.0)
s.set_editor_property("CamPivot", unreal.Vector((17 - core) * g("CellSize"), (10 - core) * g("CellSize"), 0)); s.set_editor_property("CamDist", 1150.0)
call("ApplySnapshot", (s,))
unreal.SystemLibrary.execute_console_command(world, "dc.place mana gen 20 13")
print("SHOWN")
