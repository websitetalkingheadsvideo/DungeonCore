"""In PIE on a Medium dungeon: monsters stand on top of rocks, not inside them, and back on the floor elsewhere (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor) if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
M, V = unreal.DungeonMapLibrary, unreal.Vector
n = g("GridSize"); fails = []


def check(name, ok, detail=""):
    print("ROCKTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def middle(c): return V((c % n - (n - 1) / 2) * 300, (c // n - (n - 1) / 2) * 300, 0)
def rocks(): return [p for p in g("DressParts") if isinstance(p, unreal.StaticMeshComponent) and p.static_mesh and p.static_mesh.get_name().startswith("SM_rock_")]
def body(i): return g("MonsterComps")[i].get_world_location() - grid.get_actor_location()
def top(at):
    """Highest rock right under a spot, measured apart from the game's own sum."""
    best = 0.0; at = at + grid.get_actor_location()
    for r in rocks():
        hit = r.line_trace_component(V(at.x, at.y, at.z + 220), V(at.x, at.y, at.z), True, False, False)
        if hit: best = max(best, hit[0].z - at.z)
    return best


def people(*who):
    """Puts monsters (kind, spot) in the dungeon through a save, which is the only way to choose their spots."""
    s = call("CaptureSnapshot"); m = len(who); C = [int(round(p.y / 300 + (n - 1) / 2)) * n + int(round(p.x / 300 + (n - 1) / 2)) for _, p in who]
    s.set_editor_property("MonsterIdx", [k for k, _ in who]); s.set_editor_property("MonsterRandom", [0] * m)
    for k in ("MonsterCell", "MonsterTarget", "MonsterNext"): s.set_editor_property(k, C)
    s.set_editor_property("MonsterManual", [False] * m); s.set_editor_property("MonsterMoving", [False] * m)
    s.set_editor_property("MonsterOfs", [p - middle(c) for (_, p), c in zip(who, C)]); s.set_editor_property("MonsterPos", [p for _, p in who]); call("ApplySnapshot", (s,))


grid.set_actor_tick_enabled(False); unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level")
l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed = unreal.DungeonLocationType.UNDERGROUND_LAKE, "Underground Lake", 21, 15, 3, 3, True
C = list(g("Cells")); R = list(g("Revealed")); K = list(M.get_location_cells(l, n))
for c in K: C[c] = 1; R[c] = True
s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R); call("ApplySnapshot", (s,))

spots = [r.get_world_location() - grid.get_actor_location() for r in rocks()]; check("the lake has rocks", len(spots) >= 20, len(spots))
on = [V(p.x, p.y, 0) for p in spots]; bare = middle(n // 2 * n + n // 2)
people(*[(i % 4, p) for i, p in enumerate(on)], (0, bare)); pos = list(g("MonsterPos")); call("TickMonsters")
rows = [(round(body(i).z, 1), round(top(V(body(i).x, body(i).y, 0)), 1)) for i in range(len(on))]
check("rocks really are under them", min(t for _, t in rows) > 15, rows); check("nobody's feet are below the top of the rock", all(z >= t - 0.5 for z, t in rows), rows)
check("on the bare floor they stay on the floor", abs(body(len(on)).z) < 0.5, body(len(on)).z)
check("the height stays out of the saved places", all(abs(p.z) < 0.01 for p in g("MonsterPos")), max(p.z for p in g("MonsterPos")))
ignored = all(r.get_collision_response_to_channel(unreal.CollisionChannel.ECC_VISIBILITY) == unreal.CollisionResponseType.ECR_IGNORE for r in rocks()); check("clicks still pass through the rocks", ignored)
call("SelectMonster", (0,)); call("TickMonsters"); check("the ring sits at their feet", abs(g("SelRing").get_world_location().z - grid.get_actor_location().z - body(0).z - 4) < 0.5, g("SelRing").get_world_location().z)
if g("SelectedMonster") >= 0: call("SelectMonster", (g("SelectedMonster"),))

edge = K[0]; people((0, middle(edge)), (0, middle(K[2])))
for _ in range(400): call("ShowWorkers", (0.02,))
call("TickMonsters"); work = [(round(body(i).z, 1), round(top(V(body(i).x, body(i).y, 0)), 1)) for i in range(2)]; check("workers at the wall stand on the rocks", all(z >= t - 0.5 for z, t in work), work)

high = max(range(len(on)), key=lambda i: rows[i][1]); mid = on[high]; steps = []
for k in range(-60, 61): people((0, V(mid.x + k * 3, mid.y, 0))) if k == -60 else None; g("MonsterComps")[0].set_relative_location(V(mid.x + k * 3, mid.y, 0), False, False); unreal.DungeonWorkerLibrary.stand_on_rocks(g("MonsterComps"), [V(mid.x + k * 3, mid.y, 0)], g("DressParts")); steps.append(body(0).z)
jump = max(abs(b - a) for a, b in zip(steps, steps[1:])); check("they climb, not pop", max(steps) > 30 and jump < 25, (round(max(steps), 1), round(jump, 1)))
deep = middle(K[4]); every = range(len(g("MonsterIdles"))); wade = []
for i in every:
    people((i, deep)); call("TickMonsters"); c = g("MonsterComps")[0]; mesh = c.get_skeletal_mesh_asset(); z = body(0).z
    tall = 2 * mesh.get_bounds().box_extent.z * c.get_world_scale().z; wade.append((i, mesh.get_name(), round(tall), round(z, 1), round(z + tall - 29, 1), z > 16.5 and z + tall * 0.6 > 29 and z < 29.5))
check("everyone wades in the lake with most of the body showing", all(w[5] for w in wade), [w[:5] for w in wade if not w[5]] or len(wade)); print("ROCKTEST WADE", [w[:5] for w in wade])
unreal.SystemLibrary.execute_console_command(world, "dc.clear monsters level"); grid.set_actor_tick_enabled(True)
print("ROCKTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
