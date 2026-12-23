"""In PIE: count mountain and rock mesh components on the grid, and what they hold."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())


def show(tag):
    for c in grid.get_components_by_class(unreal.InstancedStaticMeshComponent):
        m = c.get_editor_property("static_mesh")
        if m and m.get_name() in ("Cube", "Plane", "SM_EntranceRockCliff4"):
            print("MTC", tag, c.get_name(), m.get_name(), c.get_instance_count(), "current" if c in (grid.get_editor_property("MountainISM"), grid.get_editor_property("RockISM")) else "LEFTOVER")


show("start")
for s in (1, 0):
    unreal.SystemLibrary.execute_console_command(world, f"dc.load {s}")
    show(f"after load {s}")
b = unreal.load_asset("/Game/Environments/SoulCave/Environment/Meshes/Merged/SM_EntranceRockCliff4").get_bounding_box()
print("MTC rock box", b.min, b.max, "grid at", grid.get_actor_location(), "cell", grid.get_editor_property("CellSize"))
