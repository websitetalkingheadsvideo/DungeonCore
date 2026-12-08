# Locations

Scratch **location** concepts — world content stamped at Start Game, revealed by dig. **Not** timed Random Events.

Map outline: [Map.md](../Map.md) (Map Size, placement, entrances). Asset candidates: [location-asset-candidates.md](../Random%20Events/location-asset-candidates.md).
Events a revealed location fires: [location-events.md](../Random%20Events/location-events.md).

## Relationship

| Concern | Owner |
| --- | --- |
| How many / how far apart | **Map Size** at New Game |
| When the player sees them | Dig reaches reserved footprint |
| Timed boons/banes | Random Events scheduler (may later *target* a revealed location) |
| What a revealed location keeps doing | **[location-events.md](../Random%20Events/location-events.md)** |
| Dig to mountain edge | Creates a **breach** entrance (raw cave mouth); seal with Store **Entrance** module |

## Event concepts

### Underground Lake

- **Room:** 3×3 cave with a lake.
- **Workers:** Up to 2 workers can clear the lake from the room.
- **Outcome:** Clearing yields one very large room for the dungeon.
- **Time:** 20 minutes total to clear.
- **XP:** 1 XP per minute, per worker.
- **Tag lean:** `Interior`, `Resource`

### Underground Lake (Gollum's island)

Same as **Underground Lake**, plus:

- **Center tile:** Gollum's island.
- **Gollum:** When revealed, sneaks through the dungeon and can easily kill any worker or minion he finds alone.
- **Tag lean:** `Interior`, `Hazard`

### Vein of Ore

- **Worker cap:** Increases by 2.
- **Work:** 2 workers can work the vein.
- **XP:** 1 XP per minute, per worker.
- **Tag lean:** `Interior`, `Resource`

### Dark Cathedral

- **Art:** Environment is in inventory somewhere (path TBD; see asset candidates Tier B temple packs).
- **Hazard:** Option to add ghosts the player must deal with.
- **Tag lean:** `Interior`, `Hazard`

### Waterfall entrance

- **Discovery:** Dig uncovers a small 2×1 cave behind a waterfall **or** pre-stamped on perimeter as `Entrance`.
- **Effect:** Hidden / alternate entrance for the dungeon.
- **Invaders:** May use this entrance at **¼** the speed of a regular entrance (tune).
- **Tag lean:** `Entrance`
- **Pack lean:** Medieval Fantasy Cave Camp ([location-asset-candidates.md](../Random%20Events/location-asset-candidates.md))

### Bandit Camp *(new, 3 Dec 2026)*

- **Room:** 3×3 cave camp — fire, tents, table, bedding.
- **State on reveal:** `Abandoned`. Lootable immediately.
- **Catch:** the owners come back. Once `Occupied` they fortify and raid your
  tunnels for mana until cleared.
- **Events:** [location-events.md](../Random%20Events/location-events.md#bandit-camp)
- **Tag lean:** `Interior`, `Hazard`
- **Pack lean:** Medieval Fantasy Cave Camp (Tier A) — same pack as the
  Waterfall entrance, so one import covers both.

### Infested Cave *(new, 3 Dec 2026)*

- **Room:** 3×3 organic cave — biomass walls, pods, a clutch of eggs.
- **State on reveal:** `Occupied` by the clutch.
- **Work:** clear it for the room, or leave the eggs as a hazard invaders have
  to walk through.
- **Events:** [location-events.md](../Random%20Events/location-events.md#infested-cave)
- **Tag lean:** `Interior`, `Hazard`
- **Pack lean:** Alien Cave Biome (Tier A). Reads as Flesh Mutant home turf.
