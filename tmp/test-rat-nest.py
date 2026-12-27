"""In PIE on a Medium dungeon: the Rat Nest and its raids on generators, by the rules (no save slot is written).
Time is skipped by calling WorkPlaces."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
grid = next(a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor)
            if "BP_DungeonGrid" in a.get_class().get_name())
g, call = grid.get_editor_property, grid.call_method
L = unreal.DungeonMapLibrary
n = g("GridSize"); core = n // 2; fails = []
cell = lambda x, y: y * n + x


def check(name, ok, detail=""):
    print("RATTEST", "PASS" if ok else "FAIL", name, detail)
    if not ok: fails.append(name)


def cmd(c): unreal.SystemLibrary.execute_console_command(world, c)
def work(seconds): call("WorkPlaces", (seconds,))
def spawn(kind, x, y): call("DebugSpawnMonster", (kind, x, y))
def rats(): return g("Rats")
def nest(): return g("Locations")[0]
def target(): return rats().get_pack_target(0)
def chewed(): return [c.cell for c in nest().chewed]
def clear(what): cmd(f"dc.clear {what} level")


def until(test, limit=120, step=0.5):
    t = 0.0
    while t < limit:
        if test(): return t
        work(step); t += step
    return None


def setup(rest=0.2):
    """A found nest above the core, a tunnel down from it, and a 3x5 room off the tunnel."""
    clear("monsters"); clear("items")
    if len(g("Locations")): work(0.01)  # let the last dungeon give back the mana of a generator removed while chewed
    l = unreal.DungeonLocation(); l.type, l.name, l.x, l.y, l.size_x, l.size_y, l.revealed, l.rat_rest = unreal.DungeonLocationType.RAT_NEST, "Rat Nest", 16, 4, 3, 3, True, rest
    C = list(g("Cells")); R = list(g("Revealed"))
    for c in list(L.get_location_cells(l, n)) + [cell(17, y) for y in range(7, core)] + [cell(18, 11)] + [cell(x, y) for x in range(19, 22) for y in range(9, 14)]: C[c] = 1; R[c] = True
    s = call("CaptureSnapshot"); s.set_editor_property("Locations", [l]); s.set_editor_property("Cells", C); s.set_editor_property("Revealed", R)
    s.set_editor_property("Sneaker", unreal.DungeonSneakerSave())
    call("ApplySnapshot", (s,)); work(0.01); work(0.01)


# ---- the place
setup(60.0)
fresh = unreal.DungeonLocation(); check("a fresh nest waits 60 s", abs(fresh.rat_rest - 60) < 1e-6, fresh.rat_rest)
parts = [p for p in g("DressParts") if p]
check("the nest is furnished", len(parts) > 15, len(parts))
check("one pack lives in it", rats() is not None and rats().get_pack_count() == 1)
base = g("ManaRegen"); cmd("dc.place mana gen 20 10"); regen = g("ManaRegen")
check("a mana generator makes 1 mana", regen == base + 1 and g("Placed")[cell(20, 10)] == 2, (base, regen))
work(50.0); check("quiet for the first minute", target() == -1 and not chewed() and L.get_location_cells(nest(), n).count(rats().get_pack_cell(0)) == 1)

# ---- a raid on a mana generator
check("then they go for it", until(lambda: target() == cell(20, 10), 15) is not None)
t = until(lambda: bool(chewed()), 60); check("and chew it through", t is not None and chewed() == [cell(20, 10)], t)
check("its mana stops", g("ManaRegen") == base, g("ManaRegen"))
check("it is marked chewed", L.is_chewed(g("Locations"), cell(20, 10)) and not L.is_chewed(g("Locations"), cell(20, 11)))
until(lambda: nest().rat_rest > 100, 60); check("they run home and rest 3 minutes", 170 < nest().rat_rest <= 180, nest().rat_rest)

# ---- saving while it is broken
s = call("CaptureSnapshot"); call("ApplySnapshot", (s,)); work(0.01)
check("a loaded save keeps it broken", chewed() == [cell(20, 10)] and g("ManaRegen") == base, (chewed(), g("ManaRegen")))

# ---- mending
spawn(0, 20, 13); work(40.0); check("a worker 3 squares off does not mend", chewed() == [cell(20, 10)]); clear("monsters")
spawn(1, 20, 11); work(40.0); check("a minion can't mend", chewed() == [cell(20, 10)]); clear("monsters")
spawn(0, 21, 11); check("a worker beside it has a job", L.is_work_cell(g("Locations"), cell(21, 11), n))
work(28.0); check("not mended at 28 s", bool(chewed())); work(3.0)
check("mended after 30 s", not chewed() and g("ManaRegen") == regen, g("ManaRegen")); clear("monsters")

# ---- guards
setup(); cmd("dc.place mana gen 20 10"); spawn(0, 20, 12); work(30.0)
check("a worker is no guard", chewed() == [cell(20, 10)] or target() == cell(20, 10), (chewed(), target()))
setup(); cmd("dc.place mana gen 20 10"); spawn(1, 20, 12); work(60.0)
check("a minion 2 squares off keeps them home", not chewed() and target() == -1)
setup(); cmd("dc.place mana gen 20 10"); spawn(1, 20, 13); check("3 squares off is too far", until(lambda: bool(chewed()), 60) is not None)
setup(); cmd("dc.place mana gen 20 10"); until(lambda: target() != -1, 20); spawn(1, 20, 11); work(0.5)
check("a guard arriving mid-raid turns them back", target() == -1 and not chewed()); work(40.0); check("and it stays whole", not chewed())

# ---- choosing
setup(); cmd("dc.place mana gen 20 13"); cmd("dc.place monster gen 19 10"); until(lambda: target() != -1, 20)
check("the nearest goes first", target() == cell(19, 10), (target() % n, target() // n))
t = until(lambda: bool(chewed()), 60); check("a monster generator can be chewed", chewed() == [cell(19, 10)] and g("ManaRegen") == base + 1, (t, g("ManaRegen")))
call("CloseMonsterMenu", ()); call("OpenMonsterMenu", (cell(19, 10),)); check("and its menu stays shut", not g("MenuOpen"))
until(lambda: len(chewed()) == 2, 260); check("next raid takes the other", sorted(chewed()) == sorted([cell(19, 10), cell(20, 13)]), chewed())
spawn(0, 19, 11); work(31.0); call("OpenMonsterMenu", (cell(19, 10),)); check("mended, its menu opens", g("MenuOpen") and chewed() == [cell(20, 13)]); call("CloseMonsterMenu", ()); clear("monsters")
cmd("dc.clear items level"); work(0.2); check("removing a chewed one leaves mana right", not chewed() and g("ManaRegen") == base, g("ManaRegen"))
setup(); cmd("dc.place spore gen 20 10"); cmd("dc.place beam trap 20 12"); work(60.0); check("nothing else interests them", target() == -1 and not chewed())
setup(); call("RatPlaces", (0.1,)); work(30.0); check("no generators, no raid", target() == -1)

# ---- clearing
setup(); cmd("dc.place mana gen 20 10"); until(lambda: bool(chewed()), 60)
check("nothing can be built in it yet", L.needs_clearing(nest())); spawn(0, 16, 6); spawn(0, 18, 6); work(590.0)
check("two workers, not yet at 590 s", not nest().cleared, nest().work_done); work(15.0)
check("cleared after 10 minutes for two", nest().cleared, nest().work_done); work(0.1)
check("the rats are gone for good", rats().get_pack_count() == 0); check("its scenery goes", not [p for p in g("DressParts") if p])
check("the chewed generator still needs mending", chewed() == [cell(20, 10)]); clear("monsters"); spawn(0, 21, 11); work(31.0)
check("and can still be mended", not chewed() and g("ManaRegen") == base + 1); clear("monsters"); clear("items")
print("RATTEST RESULT", "ALL PASS" if not fails else f"FAILED: {fails}")
