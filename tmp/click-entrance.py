"""In PIE after test-entrance-door.py: put the mouse on Entrance INDEX's door and do what a left click does."""
import unreal
INDEX = 0
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g = grid.get_editor_property
pc = unreal.GameplayStatics.get_player_controller(world, 0)
box = list(g("EntranceClicks"))[INDEX]; cell = list(g("EntranceLeafCells"))[INDEX]
p = pc.project_world_location_to_screen(box.get_world_location(), False)
pc.set_mouse_location(int(p.x), int(p.y))
before = grid.call_method("IsBreachOpen", (cell,)); hit = grid.call_method("ClickEntrance"); after = grid.call_method("IsBreachOpen", (cell,))
print("CLICKTEST", "PASS" if hit and before != after else "FAIL", p, "handled", hit, "open", before, "->", after)
pc.set_mouse_location(int(p.x), int(p.y) + 700)
print("CLICKTEST", "PASS" if not grid.call_method("ClickEntrance") else "FAIL", "a click elsewhere is left alone")
if hit: grid.call_method("ToggleEntranceAt", (cell,))
