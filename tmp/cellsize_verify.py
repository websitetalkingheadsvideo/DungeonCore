import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
if world is None:
    raise RuntimeError("PIE world missing")

new_game = None
for widget in unreal.ObjectIterator(unreal.UserWidget):
    if widget.get_world() == world and "WBP_NewGame" in widget.get_class().get_name():
        new_game = widget
        break

if new_game is not None:
    new_game.call_method("StartDungeon")
    print("CELLSIZE_VERIFY started dungeon")
else:
    print("CELLSIZE_VERIFY new game widget missing")

grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

if grid is None:
    raise RuntimeError("grid missing")

cell = float(grid.get_editor_property("CellSize"))
grid_size = int(grid.get_editor_property("GridSize"))
print("CELLSIZE_VERIFY cell", cell, "grid", grid_size)

floor = grid.get_editor_property("Floor")
count = floor.get_instance_count()
print("CELLSIZE_VERIFY floor_instances", count)

locs = []
for i in range(count):
    xf = floor.get_instance_transform(i, True)
    loc = xf.translation
    locs.append((loc.x, loc.y, loc.z))

locs_sorted = sorted(locs, key=lambda p: (round(p[1], 1), round(p[0], 1)))
print("CELLSIZE_VERIFY floor_sample", locs_sorted[:6])

# nearest neighbor spacing on X among floors that share Y
spacings = []
for i, a in enumerate(locs):
    best = None
    for b in locs:
        if a is b:
            continue
        if abs(a[1] - b[1]) < 1.0 and b[0] > a[0]:
            dx = b[0] - a[0]
            if best is None or dx < best:
                best = dx
    if best is not None:
        spacings.append(best)

if spacings:
    print("CELLSIZE_VERIFY spacing_min", min(spacings), "spacing_max", max(spacings), "n", len(spacings))
else:
    print("CELLSIZE_VERIFY spacing missing")

stairs = grid.get_editor_property("Stairs")
print("CELLSIZE_VERIFY stairs_scale", stairs.get_editor_property("relative_scale3d") if stairs else None)
