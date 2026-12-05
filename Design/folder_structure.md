# Folder structure

Map of the **git repo** and the local **Unreal project** (`DungeonCore/`). Paths are repo-root-relative unless noted as `/Game/...` (Content Browser).

## Authority

| Layer | Where truth lives |
| --- | --- |
| Design / UX | `Design/*.md` (this tree) |
| C++ game logic | `DungeonCore/Source/DungeonCore/` when the editor is open; git also tracks a parallel `Source/DungeonCore/` — keep them in sync when editing |
| Content assets | Unreal Content Browser (`/Game/...`). `DungeonCore/Content/` is **gitignored** and incomplete for launcher-mounted packs |
| Asset library (Fab / `H:\`) | [library.md](../library.md) + `tools/asset-library/` |

**Do not** treat a missing folder under `DungeonCore/Content/` as “not in the game” — Epic vault / launcher mounts can appear under `/Game/` without a full copy on disk. See [Invaders.md](./Invaders.md).

## Repo root (git-tracked)

```
.
├── Design/                 # Design docs (look / feel / UX) — this file lives here
├── Source/DungeonCore/     # Tracked C++ mirror (see Source layout)
├── Config/                 # Sparse repo-side config (engine ini may also live under DungeonCore/)
├── Data/                   # Shared data (e.g. character-sheets JSON + schema)
├── tools/                  # Pipelines (asset-library search/migrate, hi3d helpers)
├── tmp/                    # Scratch plans, scripts, agent notes (not design truth)
├── todo/                   # Working TODO / interview notes
├── notes_future/           # Parked ideas
├── imports/                # Local pipeline output (Hi3D / Fab / Mixamo) — gitignored
├── Models/                 # Local model dumps — gitignored
├── library.md              # Owned Fab / H: pack catalog
├── TODO.md                 # Top-level project TODO
├── .cursorrules            # UE C++ agent rules
└── DungeonCore/            # Full UE project — entire folder gitignored
```

Open the game via `DungeonCore/DungeonCore.uproject` (Engine **5.8**).

## Unreal project (`DungeonCore/`)

Local only (listed in `.gitignore` as `DungeonCore/`).

```
DungeonCore/
├── DungeonCore.uproject
├── Config/                 # DefaultEngine / Game / Input / Editor / Niagara
├── Content/                # → /Game/  (see Content layout)
├── Source/DungeonCore/     # Runtime module (authoritative when building in UE)
├── Plugins/                # e.g. RLPlugin (Reallusion)
├── Binaries/ Intermediate/ Saved/ DerivedDataCache/   # generated
└── TODO.md                 # Project-local notes (optional)
```

## Content (`DungeonCore/Content/` → `/Game/`)

Canonical **game** folders (prefer these for new work):

| Disk / `/Game` | Role |
| --- | --- |
| `Maps/` | Levels — e.g. `L_NewGame`, `Test`; `Maps/Dev/` for scratch |
| `Monsters/` | Defender families: `Core`, `Undead`, `Orcs`, `Mutants`, `EvilFairies`, `Fungal`, `Spiders`, … Tier subfolders (`Worker` / `Minion` / `Elite` / `Boss`) + Paragon hero packs where migrated |
| `Invaders/` | Intruder meshes / Paragon* packs / shared; custom rows (Dwarf, Wizard, Thelma, Eva, …) |
| `Environments/` | Migrated biome / dungeon packs (Crystal_Cave, FantasyDungeon, GothicCathedral, …) |
| `Props/` | Dressing, weapons, `StoreItems`, loot |
| `UI/` | `Fonts/`, `Icons/` (`.uasset` only — no loose PNG next to textures), `Textures/` |
| `Data/` | DataTables (difficulty, random events, …) |
| `VFX/`, `SFX/` | Niagara / audio packs in use |
| `Animation/`, `CC_Rigs/`, `CC_Shaders/`, `CharacterCreator/` | Shared anim + Character Creator support |
| `Python/` | Editor Python (e.g. capture scripts) |

**Pack roots at Content top level** (migrate leftovers / Epic defaults) — prefer relocating into `Environments/`, `Invaders/`, or `Monsters/` when a pack becomes first-class:

Examples on disk today: `Alien_Cave_biome`, `Legendary_Forge`, `Modular_Sewer_Kit`, `SoulCave`, `Underwater_shipwreck`, `ParagonTerra`, `Eva`, `Medieval_Assassin_Girl`, `Fab/`, …

**Conventions**

- Defender heroes: `/Game/Monsters/<Family>/Paragon*/…` (Rampage may still sit at `/Game/ParagonRampage` — see [Invaders-Paragons.md](./Invaders-Paragons.md)).
- Invader Paragon: `/Game/Invaders/Paragon*/…`.
- Review maps: Content Browser + maps such as `L_MonsterTierGallery`, `L_Store`, `L_NewGame` (see Design docs for which map is authoritative per topic).
- Scale: **1 gameplay block = 10 ft = 300 UU**.

## Source (C++ module `DungeonCore`)

Public / Private mirror. **Live editor build** uses `DungeonCore/Source/DungeonCore/`.

| Area | Path (under `…/DungeonCore/`) | Notes |
| --- | --- | --- |
| Character sheets / units | `Public|Private/Character/` | Sheets, party state, runtime component |
| Run / difficulty / time / events | `Public|Private/Run/` | Present on UE-project Source |
| Save | `Public|Private/Save/` | |
| Settings | `Public|Private/Settings/` | UE-project Source |
| UI | `Public|Private/UI/` | Store HUD, drag/drop, sheet inspect |
| Data rows | `Public/Data/` | Asset / table row types |
| Sim / grid | `Public|Private/Sim/` (+ `Sim/Grid/`) | On **repo** `Source/`; may lag UE tree |
| World visuals | `Public|Private/World/` | Repo `Source/` |
| Game / Player | `Public|Private/Game/`, `…/Player/` | Repo `Source/` |

Targets / build: `DungeonCore.Target.cs`, `DungeonCoreEditor.Target.cs`, `DungeonCore.Build.cs`.

If you edit C++, change the tree the editor compiles (`DungeonCore/Source/…`) and sync the tracked `Source/` mirror when committing.

## Design (`Design/`)

| Path | Role |
| --- | --- |
| `*.md` | Look / feel / systems (General, Store, Monsters, Invaders, …) |
| `folder_structure.md` | This map |
| `Reference Images/` | Canonical 2D refs / icons (versioned filenames — never overwrite) |
| `Random Events/` | Event data (e.g. `events.json`) beside [Random Events.md](./Random%20Events.md) |

Agent rule: do **not** edit `Design/` unless the user explicitly allows it in chat.

## Tools & pipelines

```
tools/
└── asset-library/
    ├── search_library.py          # theme / asset path lookup
    ├── pack-roots.json            # pack id → /Game mount
    ├── library-manifest.yaml
    ├── Sync-PackRoots.ps1
    ├── Get-MigratePackCommand.ps1 # Fab / H: subset migrate
    └── update_library_table.py
```

Related skills: `.cursor/skills/asset-library-lookup`, `fab-asset-migration`, `store-icon-pipeline`, `hi3d-image-to-3d`.

## External / local-only

| Path | Role |
| --- | --- |
| `H:\Unreal Assets\<PackId>\` | Purchased packs (not in repo) |
| `imports/` | Hi3D GLB, Fab staging, Mixamo, etc. |
| `Models/` | Local model exports |
| Fab launcher vault | May mount under `/Game/` without copying into `Content/` |

## Related docs

- [library.md](../library.md) — owned assets
- [Invaders.md](./Invaders.md) — `/Game/Invaders` vs disk
- [Invaders-Paragons.md](./Invaders-Paragons.md) — Paragon path conventions
- [Monsters.md](./Monsters.md) — defender tier grid + `/Game/Monsters`
- [Store.md](./Store.md) — UI icons path rules
- [General.md](./General.md) — grid / art pillar
)
