"""In PIE: aim the game camera at a grid square. CELL None = breach INDEX. DIST = how far back."""
import unreal
INDEX, CELL, DIST = 0, None, 2500
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g = grid.get_editor_property
n, s = g("GridSize"), g("CellSize")
x, y = CELL or (lambda b: (b % n, b // n))(list(g("BreachCells"))[INDEX])
grid.set_actor_tick_enabled(False)  # it re-aims the camera every frame
cam = grid.get_component_by_class(unreal.CameraComponent)
target = grid.get_actor_location() + unreal.Vector((x - (n - 1) / 2) * s, (y - (n - 1) / 2) * s, 0)
cam.set_world_location(target - cam.get_forward_vector() * DIST, False, False)
print("LOOK", x, y)
