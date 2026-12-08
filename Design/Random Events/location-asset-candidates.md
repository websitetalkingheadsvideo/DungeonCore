# Random location — asset candidates (Fab batch, Dec 2026)

Pass over the **58 new Fab library items** added Dec 2026 (all from **LAYA DESIGN** and **Macbry**). Judged against [locations.md](../Map/locations.md) and the dungeon/mountain setting.

Everything below is **UE 5.1–5.8**, Epic-skeleton scale, LODs + collisions, ships with a showcase level + an asset showcase level.

---

## Tier A — use as Random locations

| Pack | Seller | Meshes | Why | Status |
| --- | --- | --- | --- | --- |
| **Medieval Fantasy Cave Camp** | LAYA | 79 | Best single pick. Cave + **waterfall** + **campfire** + tents, table, chair, bed, papers, glass. Covers the **Waterfall entrance** event *and* gives an occupied bandit-camp location with real prop dressing. Packaged-level prefabs, procedural foliage volumes. | not downloaded |
| **Modular Legendary Forge** | Macbry | 106 | Biggest content win in the batch. **Dwarven forge inside a cave**, modular walls/floors/roofs, **lava with distance-field edge detection**, 12 master materials + 58 instances, Niagara fog/smoke/snow. Doubles as a lava/fire theme source and lava-trap tech. | not downloaded |
| **Crystal Cave** | LAYA | 31 | Architecture + crystals + modules + nature. Dwarven/temple/water tags. Natural fit for **Vein of Ore** or a crystal grotto. | **already in project** `/Game/Environments/Crystal_Cave` (22 MB) |
| **Sewers Modular kit** | LAYA | 61 | Tunnels, pipes, **water Blueprint**, smoke FX, Nanite-ready. Flooded-tunnel location; the water BP is reusable for **Underground Lake**. | not downloaded |
| **Shipwreck Underwater** | LAYA | 74 | Destroyed ship parts, planks, corals, fish, **treasure**, water Blueprint. Sunken-ship variant of **Underground Lake** / Gollum's island, plus treasure props. | not downloaded |
| **Alien Cave Biome** | LAYA | 20 | Organic / infested / eggs / pods / toxic. Fits the **Flesh Mutant** family's home turf as a corrupted cave. Smallest of the three Andy flagged. Shares its organic assets with *ALIEN BIOMASS*, so don't buy both for the same look. | not downloaded |

## Tier B — mine for props, don't import whole

- **Abandonned Temple** (68 meshes) — overgrown church/temple, interior + exterior, ivy. Closest match in the library to the **Dark Cathedral** event, whose art is listed as "path TBD".
- **Runestone Forest** (45) — runic stones + wooden structures. Ritual/magic room dressing; also Dark Cathedral.
- **Fantasy Ruins** — ruined stone + rune architecture, rubble. Buried-ruin location.
- **Fantasy Portal** (36) — portal structure. Candidate store item or late-game location.
- **Ancient Temple Fantasy / Egyptian Temple Modular Kit / Desert Temple Modular Kit** — tomb and crypt dressing (pillars, sarcophagi-style props).
- **Jungle Ruins Modular Kit** — overgrown ruins, waterfalls.
- **Red Canyon Desert Biome** — rock and cliff meshes for the mountain exterior on the Start Game overview.
- **Science Fiction Crystal planet** (Macbry) — contains crystal caves and red crystal meshes; alternate crystal colours for the core chamber / theme tinting.
- **ALIEN BIOMASS: Modular Research Facility** — organic biomass walls; overlaps Alien Cave Biome.
- **Monolith Sanctuary / Monolith Megastructure** — monolith slabs, possible core-chamber obelisks.
- **Castle Modular Kit / Medieval Fantasy City Kit / Fantasy Kingdom Capital Kit / Fantasy Forest Village Kit / Old Windmills Modular** — surface world: where invaders come from, and backdrop for the mountain overview.
- **Bunker Kit** (76) — modular concrete interior/exterior, generator, computer. Modern military, off-theme, but the corridors could reskin as a sealed vault. Low priority.

## Tier C — skip for this project

Sci-fi, modern or tropical, no dungeon use: Sun Temple Modular Kit, Beach House Modular Kit, Sci-Fi Brutalist Palace, Modular Space cantina, Citadel City Kit, Luxury Spaceship Kit, Science Fiction Valley Town, Evil Planet Kit, MEGASTRUCTURE: Fallen City, City of Heights, MEGASTRUCTURE: Alien Modular Sci-Fi World, Tropical Island Biome, Alpine Mountains Villa, Data Center Modular Kit, Spaceship Kit Interior/Exterior, Asian Rice Terrace, Modern Villa Modular Kit, Asteroid Base kit, Abandonned Brutalist Kit, Martial Art Training School, Science Fiction City, Tropical Science Fiction City, Sci-Fi Snow station modular Pack, Mountain Base, Ancient Desert City, Synthwave City Kit, Alien Desert Station, Science Fiction Planet kit, City of Gods, Cyberpunk City, Science Fiction Dam City, Sci-Fi Grassland, Gas Station - Road 66.

---

## Before importing any of these

1. **Project Settings → Rendering → Auto Exposure → Extend default luminance range** must be on. Every LAYA pack requires it; one-time, project-wide.
2. **HDRI Backdrop plugin** must be enabled for *Cave Camp* and *Runestone Forest*.
3. *Modular Legendary Forge* needs **distance fields** and **global illumination** enabled (its lava edge detection depends on distance fields).
4. These install as **top-level pack folders**. Per project convention, move meshes into `/Game/Environments/<PackName>` and any reusable props into `/Game/Props` rather than leaving loose pack folders at the Content root.
5. **Scale check:** 1 gameplay block = 10 ft = **300 UU**. These are Epic-skeleton scale, not grid scale — check pivots before snapping anything to the sim grid.
