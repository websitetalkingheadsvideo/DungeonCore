"""In PIE: open the Support & Intel category and list its rows."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
hud = grid.get_editor_property("HUD")
box = hud.get_editor_property("Box_Cat_Support") if hasattr(hud, "get_editor_property") else None
for w in unreal.WidgetLibrary.get_all_widgets_of_class(world, unreal.UserWidget, False):
    if "StoreItem" in w.get_class().get_name() and w.get_editor_property("ItemIndex") in (10, 16, 17):
        print("SUPROW", w.get_editor_property("ItemIndex"), w.get_editor_property("Label"), "in", w.get_parent().get_name())
        w.get_parent().set_visibility(unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
