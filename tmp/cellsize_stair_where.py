import unreal

ed = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
world = ed.get_game_world()
grid = None
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
    if "BP_DungeonGrid" in actor.get_class().get_name():
        grid = actor
        break

cell = float(grid.get_editor_property("CellSize"))
grid_size = int(grid.get_editor_property("GridSize"))
idx = 576
x = idx % grid_size
y = idx // grid_size
center = grid.call_method("CellCenter", (idx,))
print("CELLSIZE_WHERE cell", x, y, "center", center)

stairs = grid.get_editor_property("Stairs")
print("CELLSIZE_WHERE stair_count", stairs.get_instance_count())
for i in range(stairs.get_instance_count()):
    xf = stairs.get_instance_transform(i, True)
    print("CELLSIZE_WHERE stair", i, "loc", xf.translation, "rot", xf.rotation.rotator(), "scale", xf.scale3d)

fog = grid.get_editor_property("Fog")
print("CELLSIZE_WHERE fog_rel", fog.get_editor_property("relative_scale3d"), fog.get_editor_property("relative_location"))
print("CELLSIZE_WHERE fog_world", fog.get_world_scale(), fog.get_world_location())
mesh = fog.get_editor_property("static_mesh")
print("CELLSIZE_WHERE fog_mesh", mesh.get_name() if mesh else None, "instances", fog.get_instance_count())
if mesh:
    b = mesh.get_bounds()
    ws = fog.get_world_scale()
    print("CELLSIZE_WHERE fog_extent", b.box_extent, "world_xy", b.box_extent.x * 2.0 * ws.x, b.box_extent.y * 2.0 * ws.y)
    print("CELLSIZE_WHERE map_span", grid_size * cell)

wall = grid.get_editor_property("WallTall")
print("CELLSIZE_WHERE walltall", wall.get_instance_count() if wall else None)
if wall and wall.get_instance_count() > 0:
    xs = []
    zs = []
    for i in range(wall.get_instance_count()):
        xf = wall.get_instance_transform(i, True)
        xs.append(xf.translation.x)
        zs.append(xf.translation.z)
    print("CELLSIZE_WHERE wall_x", min(xs), max(xs), "z", min(zs), max(zs), "scale", wall.get_instance_transform(0, True).scale3d)

ceil = grid.get_editor_property("Ceil")
print("CELLSIZE_WHERE ceil", ceil.get_instance_count() if ceil else None)
if ceil and ceil.get_instance_count() > 0:
    cxf = ceil.get_instance_transform(0, True)
    print("CELLSIZE_WHERE ceil0", cxf.translation, cxf.scale3d)

actor_loc = grid.get_actor_location()
print("CELLSIZE_WHERE grid_actor", actor_loc)
