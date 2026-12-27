"""In PIE after show-lake-spiders: how tall each body is (mesh and live bounds) and what the pools are made of."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
g = grid.get_editor_property
for c in g("MonsterComps"):
    m = c.get_skeletal_mesh_asset(); b = m.get_bounds(); o, e, _ = unreal.SystemLibrary.get_component_bounds(c)
    print("TALL", m.get_name(), "scale", c.get_world_scale().z, "mesh", round(b.origin.z, 1), round(b.box_extent.z, 1), "live top", round(o.z + e.z - c.get_world_location().z, 1), "live low", round(o.z - e.z - c.get_world_location().z, 1))
for p in g("DressParts"):
    if isinstance(p, unreal.StaticMeshComponent) and p.static_mesh.get_path_name().startswith("/Engine"): print("POOL", p.static_mesh.get_name(), p.get_material(0).get_path_name(), type(p.get_material(0)).__name__, p.get_world_location().z)
