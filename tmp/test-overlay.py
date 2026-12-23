"""In PIE with dc.debug.grid on: dig a big area, fake one breach, run a path search. Then look at the overlay."""
import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
g = grid.get_editor_property
n = g("GridSize"); core = n // 2
unreal.SystemLibrary.execute_console_command(w, f"dc.dig {core} {core} 10")
grid.call_method("BFS", (core * n + core,))
arr = g("BreachCells"); arr.append((core + 2) * n + core + 2)
print("OV3 open", sum(1 for c in g("Cells") if c), "breach", list(g("BreachCells")), "dist", sum(1 for d in g("Dist") if d >= 0))
unreal.SystemLibrary.execute_console_command(w, "dc.debug.grid 1")
