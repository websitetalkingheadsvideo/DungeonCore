"""In PIE with an Entrance up: flip door 0, then print its turn for a second and a half (run twice to flip it back)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
grid.set_actor_tick_enabled(True)
leaf = list(grid.get_editor_property("EntranceLeaves"))[0]; cell = list(grid.get_editor_property("EntranceLeafCells"))[0]
start = round(leaf.get_relative_transform().rotation.rotator().yaw, 1)
grid.call_method("ToggleEntranceAt", (cell,))
seen, t = [], [0.0]


def tick(dt):
    t[0] += dt; seen.append(round(leaf.get_relative_transform().rotation.rotator().yaw, 1))
    if t[0] > 1.5:
        unreal.unregister_slate_post_tick_callback(h); unreal.log(f"SWING from {start}: {seen[::max(1, len(seen) // 8)]} end {seen[-1]}")


h = unreal.register_slate_post_tick_callback(tick)
