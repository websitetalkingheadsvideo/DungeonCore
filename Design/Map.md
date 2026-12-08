# Map

The **Map** is the mountain the player digs into: its bounds, its layout rules, where the world meets the surface, and the content seeded inside it. It is generated at Start Game for stratum 1, and deeper strata are generated when they unlock. After that it changes only by digging and building.

**Not the Map:** [Random Events](./Random%20Events.md) are timed boons/banes/choices on a scheduler. Locations and their reactive events can *live on* the map, and events may *target* a revealed location, but neither owns the map. The map owns placement; events own timing.

Related: [Dungeon Core Levels.md](./Dungeon%20Core%20Levels.md) (vertical strata), [General.md](./General.md) (grid, 1 block = 10 ft = 300 UU), [Store.md](./Store.md) (Map Table, Scrying Lens, Entrance module), [Invaders.md](./Invaders.md) (entrance pathing, Scout party intel).

## Ownership

| Concern | Owner |
| --- | --- |
| Mountain bounds, core placement, fog of war, dig grid | **Map** |
| Location catalog, stamping, reveal | **Map** ([locations.md](./Map/locations.md)) |
| Entrances / breaches, sealing | **Map** (Store item is the player-facing tool) |
| What a revealed location keeps doing | Map content: [location-events.md](./Random%20Events/location-events.md) |
| Timed boons/banes, Will delivery, frequency | Random Events (`Randomness`) |
| Map Size setting on the New Game card | [New Game.md](./New%20Game.md) (row only; rules live here) |

## Map Size (New Game setting)

**Small / Medium / Large**, default **Medium**. Saved with the game. Independent of **Randomness** and Difficulty. Odd sizes so the 3×3 core sits dead-center. Vertical depth is not this knob; it follows core strata.

| Size | Horizontal bounds (blocks) | World (UU) | Pre-placed locations | Entrance-tagged among them |
| --- | --- | --- | ---: | ---: |
| Small | 25×25 | 7500² | 3 | 1 |
| Medium | 35×35 | 10500² | 5 | 1–2 |
| Large | 49×49 | 14700² | 8 | 2–3 |

Hard dig **bounds** = the side of the mountain. You cannot dig past the envelope.

## Generation

**Start Game (stratum 1 only):**

1. Carve the mountain interior to Map Size bounds.
2. Place the powered 3×3 core at center.
3. Store one **run seed**.
4. Roll and **stamp** stratum 1 location footprints into undug stone (count from table).
5. Player digs; when the dig front hits a reserved footprint, the location **reveals**.

**Strata unlock (core level 4, 7):** generate the next stratum from the run seed + stratum index, then stamp its `Interior` locations. No entrances on deeper strata.

## Strata

Map Size sets the horizontal footprint. Strata stack beneath the core room ([Dungeon Core Levels.md](./Dungeon%20Core%20Levels.md)).

| Stratum | Unlocks | Generated | Contents |
| --- | --- | --- | --- |
| 1 | Start | Start Game | Core, entrance-tagged locations, interior locations |
| 2 | Core level 4 | On unlock | Interior locations only |
| 3 | Core level 7 | On unlock | Interior locations only |

- Locked strata are **not generated**. Breaches and pockets open only on unlocked strata.
- Generation depends only on the run seed + stratum index, so results do not depend on unlock timing or reloads.

Layout examples (structure only, not a style guide):
[start-map-two-locations-example-v1.png](<./Reference Images/Random Events/start-map-two-locations-example-v1.png>), [built-dungeon-layout-example-v1.jpg](<./Reference Images/Random Events/built-dungeon-layout-example-v1.jpg>).

## Placement constraints (v1)

| Tag | Rule |
| --- | --- |
| `Entrance` | Footprint on **mountain perimeter**; surface path when revealed. At least 1 per run. |
| `Interior` | Undug volume except exclusion zones. |

- No overlap with core or other locations (padding at least 1 block).
- Min distance from core (placeholders): entrances at least **8** blocks; interior at least **5**.
- Multiple entrances prefer different perimeter sides (N/E/S/W).
- Optional biome filter from the New Game theme.
- Locations do not auto-connect; the dig graph is player-made.

## Entrances and breaches

Digging **into** an edge cell **opens an entrance** (does not fail).

| Kind | How | Default |
| --- | --- | --- |
| Pre-placed `Entrance` location | Reserved on perimeter at start | Reveals when dig reaches it |
| Player-cut breach | Dig any mountain-edge cell from inside | **Raw cave mouth**, invaders can path in |

**Store: Entrance module** — placed on a breach / edge opening: frame + door + lights (theme shells later). A cave mouth alone is valid and lets invaders in. A **closed door** seals that entrance. Distinct from interior Door / archway thresholds ([Theme.md](./Theme.md), [General.md](./General.md)).

## Fog of war

Beyond dug floor, fog stays clear for **2** grid squares by default. **Map Table** +1 each (max two, cap 4). **Scrying Lens** clears a local ring and shows invaders. Stacking between the two is an open question in [Store.md](./Store.md#open-questions-for-these). Random Events may never reveal fog to show an event; they use fog-edge markers.

## Locations

Catalog and concepts: [locations.md](./Map/locations.md). Asset candidates: [location-asset-candidates.md](./Random%20Events/location-asset-candidates.md).

## Open questions

- Are Map Size location counts **per run** or **per stratum**? Lean: per run, spread across strata; stratum 1 keeps the entrances.
- Entrance-tagged locations and breaches are **stratum 1 only** (assumed; they connect to a surface path). Confirm.
- Min distances (entrance 8 / interior 5): must fit 3 locations + 1 entrance on Small.
- Fog tell for unrevealed location footprints (blank, or a hint).
- Footprint sizes and rewards per location (catalog is still scratch).
- Do location events run on their own timer or the global event budget (lean: own timer).
- Map Table vs Scrying Lens stacking.

## Build status

Documented only. Nothing built: `MapSize` setting, `WBP_NewGame` row, dig bounds, stamping, reveal, breach, Entrance module. Build order: [random-events-plan.md](../todo/random-events-plan.md) Phases 1–4.
