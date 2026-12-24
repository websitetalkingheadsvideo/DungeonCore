"""In PIE with a dungeon started: buy, refuse, turn, remove, save and reload the Entrance (no save slot is written)."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
old = grid.call_method("CaptureSnapshot"); old.set_editor_property("Locations", []); grid.call_method("ApplySnapshot", (old,))  # no hidden places to dig into
g = grid.get_editor_property
fails = []
n = g("GridSize"); core = n // 2; cs = g("CellSize")


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)


def check(name, ok, detail=""):
    print("ENTTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def drag(cell, item=17):
    """What dropping a store row on a square does."""
    grid.call_method("StoreDragStart", (item,))
    ok = grid.call_method("CanPlaceAt", (cell % n, cell // n))
    grid.call_method("TryPlace", (cell % n, cell // n))
    return ok


halves = lambda: [d for d in g("EntranceDoors") if unreal.SystemLibrary.is_valid(d)]
doors = lambda: halves()[::2]  # each Entrance is two doors back to back
for dx, dy in ((-1, 0), (0, 1), (1, 0), (0, -1)):
    x, y = core + 2 * dx, core + 2 * dy
    while not g("Mountain")[y * n + x]:
        cmd(f"dc.dig {x} {y}"); x, y = x + dx, y + dy
br = list(g("BreachCells"))
cmd("dc.mana 100"); m = g("Mana")
check("refused in the core room", not drag((core + 1) * n + core + 1) and not doors() and g("Mana") == m)
check("refused in a tunnel", not drag(core * n + core - 5) and not doors() and g("Mana") == m)
check("goes on a breach", drag(br[0]) and len(doors()) == 1 and g("Placed")[br[0]] == 18)
check("costs 100", abs(m - g("Mana") - 100) < .01, g("Mana"))
cmd("dc.mana 100"); m = g("Mana")
check("one per breach", not drag(br[0]) and len(doors()) == 1 and g("Mana") == m)
for b in br[1:]: cmd(f"dc.place entrance {b % n} {b // n}")
check("all four sides", len(doors()) == 4)
loc = grid.get_actor_location()
for b, d in zip(sorted(br), doors()):
    lo, hi = unreal.SystemLibrary.get_component_bounds(d)[0:2]
    wide, tall = 2 * max(hi.x, hi.y), 2 * hi.z
    edge = ((lo.x - loc.x) / cs + (n - 1) / 2 - b % n, (lo.y - loc.y) / cs + (n - 1) / 2 - b // n)
    check(f"one cell wide and tall, on the outer line {b % n},{b // n}", abs(wide - cs) < 2 and abs(tall - cs) < 2 and abs(max(map(abs, edge)) - .5) < .15 and abs(lo.z - hi.z) < 2,
          f"{wide:.0f} x {tall:.0f}, offset {edge[0]:.2f} {edge[1]:.2f}, bottom {lo.z - hi.z:.1f}")
yaw = list(g("ItemYaw")); pos = [d.get_relative_transform().translation for d in doors()]
grid.call_method("RotateItemTo", (br[0], (yaw[br[0]] + 1) % 4))
check("turning leaves it in its wall", list(g("ItemYaw")) == yaw and [d.get_relative_transform().translation for d in doors()] == pos and len(halves()) == 8)
snap = grid.call_method("CaptureSnapshot")
cmd(f"dc.clear items {br[1] % n} {br[1] // n}")
check("can be removed", len(doors()) == 3 and g("Placed")[br[1]] == 0)
cmd(f"dc.place mana gen {core + 1} {core + 1}"); inst = g("ItemInst")[(core + 1) * n + core + 1]
check("other items still place", g("Placed")[(core + 1) * n + core + 1] == 2 and inst == g("ManaGens").get_instance_count() - 1)
cmd("dc.clear items level"); check("clear level removes doors", not doors())
grid.call_method("ApplySnapshot", (snap,))
check("comes back on load", len(halves()) == 8 and list(g("ItemYaw")) == yaw and [d.get_relative_transform().translation for d in doors()] == pos)
cmd("dc.load 0"); check("loading another map clears them", not doors())
grid.call_method("ApplySnapshot", (snap,))
print("ENTTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
