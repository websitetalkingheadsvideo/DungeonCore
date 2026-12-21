import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
print("STAIR_VERIFY world", world.get_name() if world else None)

new_game = None
for widget in unreal.ObjectIterator(unreal.UserWidget):
    if world is not None and widget.get_world() == world and "WBP_NewGame" in widget.get_class().get_name():
        new_game = widget
        break

print("STAIR_VERIFY new_game", new_game.get_path_name() if new_game else None)
if new_game is None:
    raise RuntimeError("WBP_NewGame instance not found in PIE world")

new_game.call_method("StartDungeon")
print("STAIR_VERIFY called StartDungeon via call_method")

hud = None
grid = None
for widget in unreal.ObjectIterator(unreal.UserWidget):
    if widget.get_world() == world and "WBP_DungeonHUD" in widget.get_class().get_name():
        hud = widget
        print("STAIR_VERIFY hud", widget.get_path_name())

for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    class_name = actor.get_class().get_name()
    if "BP_DungeonGrid" in class_name:
        grid = actor
        print("STAIR_VERIFY grid", actor.get_path_name(), actor.get_actor_location())

if grid is not None:
    names = list(grid.get_editor_property("ItemNames"))
    costs = list(grid.get_editor_property("ItemCosts"))
    print("STAIR_VERIFY names", names)
    print("STAIR_VERIFY costs", costs)
    print("STAIR_VERIFY last", names[-1] if names else None, costs[-1] if costs else None)
    stairs = grid.get_editor_property("Stairs")
    print("STAIR_VERIFY stairs_comp", stairs)
    if stairs is not None:
        mesh = stairs.get_editor_property("static_mesh")
        print("STAIR_VERIFY stairs_mesh", mesh)
        print("STAIR_VERIFY stairs_mesh_name", mesh.get_name() if mesh else None)
        print("STAIR_VERIFY stairs_mesh_path", mesh.get_path_name() if mesh else None)

if hud is None:
    print("STAIR_VERIFY hud missing")
else:
    hud.call_method("OpenCategory", (5,))
    print("STAIR_VERIFY OpenCategory 5")
    hud.call_method("OpenCategory", (5,))
    print("STAIR_VERIFY OpenCategory 5 again")
    store_item = hud.get_editor_property("StoreItem_16")
    print("STAIR_VERIFY StoreItem_16", store_item)
    if store_item is not None:
        print("STAIR_VERIFY label", store_item.get_editor_property("Label"))
        print("STAIR_VERIFY index", store_item.get_editor_property("ItemIndex"))
        print("STAIR_VERIFY vis", store_item.get_visibility())
    support = hud.get_editor_property("Box_Cat_Support")
    print("STAIR_VERIFY support_vis", support.get_visibility() if support else None)
