"""In PIE: 1st run starts a dungeon from the New Game screen, 2nd run exercises the dc.* commands."""
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next((a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
             if "BP_DungeonGrid" in a.get_class().get_name()), None)
if grid is None:
    cls = unreal.load_object(None, "/Game/UI/WBP_NewGame.WBP_NewGame_C")
    widgets = unreal.WidgetLibrary.get_all_widgets_of_class(world, cls, False)
    print("DCTEST starting dungeon, widgets:", len(widgets))
    widgets[0].call_method("StartDungeon")
else:
    def run(cmd):
        unreal.SystemLibrary.execute_console_command(world, cmd)
        print("DCTEST", cmd, "-> Mana", round(grid.get_editor_property("Mana"), 2),
              "Max", grid.get_editor_property("MaxMana"))
    for c in ("dc.ping", "dc.mana", "dc.mana -30", "dc.mana 10", "dc.mana 99999", "dc.mana -99999", "dc.mana banana"):
        run(c)
    grid.set_editor_property("Mana", grid.get_editor_property("MaxMana"))
