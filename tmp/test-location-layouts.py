"""In the editor (no PIE needed): roll many dungeons of each size and check where the hidden places land."""
import unreal
M = unreal.DungeonMapLibrary
COUNT = {25: (unreal.DungeonMapSize.SMALL, 3, 1), 35: (unreal.DungeonMapSize.MEDIUM, 5, 1), 49: (unreal.DungeonMapSize.LARGE, 8, 2)}
FALL = unreal.DungeonLocationType.WATERFALL_ENTRANCE
fails = {}


def basin(n):
    """BP_DungeonGrid.BuildMountain's outline: True is mountain."""
    r, c, out = n * .5 - 4, (n - 1) * .5, []
    for i in range(n * n):
        x, y = i % n - c, i // n - c
        out.append((x * x + y * y) ** .5 > r * (1 + (.07 * x * y + .055 * (x * x - y * y)) / (r * r)))
    return out


def breaches(m, n, cells):
    """RefreshBreaches' rule: a square whose outward neighbor on either axis is mountain."""
    h = n // 2
    return [i for i in cells if m[i + (-1 if i % n < h else 1)] or m[i + (-n if i // n < h else n)]]


def bad(name, n, seed):
    fails.setdefault(name, []).append((n, seed))


kinds = {}
for n, (size, want, doors) in COUNT.items():
    m, core = basin(n), n // 2
    for seed in range(300):
        L = list(M.generate_locations(seed * 7919, size, n, m)); cells = [list(M.get_location_cells(l, n)) for l in L]
        key = lambda q: [(l.type, l.x, l.y, l.size_x, l.size_y) for l in q]
        if seed < 20 and key(L) != key(M.generate_locations(seed * 7919, size, n, m)): bad("same seed, same places", n, seed)
        if len(L) != want or sum(l.type == FALL for l in L) != doors: bad("count", n, seed)
        flat = [c for q in cells for c in q]
        if len(set(flat)) != len(flat) or any(m[c] for c in flat): bad("overlap or in the mountain", n, seed)
        for a in range(len(L)):
            for b in range(a):
                if min(max(abs(p % n - q % n), abs(p // n - q // n)) for p in cells[a] for q in cells[b]) < 2: bad("too close together", n, seed)
            near = min(max(abs(p % n - core), abs(p // n - core)) for p in cells[a])
            edge = breaches(m, n, cells[a])
            kinds[(n, str(L[a].type))] = kinds.get((n, str(L[a].type)), 0) + 1
            if L[a].type == FALL and (len(edge) != 1 or near < 7): bad("waterfall must open exactly one way in", n, seed)
            if L[a].type != FALL and (edge or near < 5): bad("inside place on the edge or by the core", n, seed)
        if len({l.type for l in L if l.type != FALL}) != want - doors: bad("repeats", n, seed)
for k, v in sorted(kinds.items()): print("LAYOUT", k, v)
print("LAYOUT RESULT", "ALL PASS" if not fails else {k: (len(v), v[:3]) for k, v in fails.items()})
