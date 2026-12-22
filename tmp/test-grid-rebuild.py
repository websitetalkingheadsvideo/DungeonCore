"""In PIE with a dungeon started: rebuild the grid and check cell counts add up."""
import unreal

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g = lambda n: grid.get_editor_property(n)


def show(tag):
    m = list(g("Mountain"))
    print("GRIDTEST", tag, "size", g("GridSize"), "cells", len(m), "mountain", sum(m),
          "rock", g("Rock").get_instance_count(), "floor", g("Floor").get_instance_count(),
          "sum ok", sum(m) + g("Rock").get_instance_count() + g("Floor").get_instance_count() == len(m))


show("after start")
grid.call_method("Rebuild")
show("after rebuild")
