# Texture audit v2 — corrected method, 13 Dec 2026

Supersedes `texture-audit-2026-12-13.md`, which was withdrawn: it resolved
MaterialInstances to their shared parent and audited the template.

**Method now:** MaterialInstance → read `TextureParameterValues` on the instance.
Plain Material → check the node *class* driving each output (`TextureSample` counts,
`Constant` / `MaterialFunctionCall` do not). ORM counts as roughness.

**Excluded as legitimately map-free:** CC `tearline`, `eye_occlusion`, `eyelash`,
`cornea`. **Excluded as bought packs:** Paragon, Hollow Walker, FleshMutantMonster,
Character_001, `/Skins/`, GKnight (trim-sheet material, `tileA–D` + `color` + `normals`
— complete, earlier flag was a matcher fault).

Covered 70 of 89 scoped skeletal meshes; the remaining 19 are GKnight variants.

---

## The systemic finding: no normal map on the CC characters

These have **Base Color + ORM set, and no Normal Map**. Roughness is present —
it rides in the ORM green channel. One missing parameter, same cause across the roster.

**Evil Fairies** — `dark_fairy_boss_v1` … `v12` (all twelve), `dark_fairy_elite_v1`,
`dark_fairy_Minion_v1`
**Fungal** — `Fungal_Minion`, `Fungal_Worker_v2`, `Fungal_Queen`, `fungal_Knight_v3`,
`Fungal_Knight_unreal`, `SK_FungiInfestedKnight`, `Fungal_Elegance_v1`
**Undead** — `litch_v1`, `skeleton_v1`, `Zombie`, `Skeleton_v2`
**Orcs** — `elite_orc`, `Orc_Boss_unreal`, `Orc_Minion_Unreal`
**Mutants** — `mutant_worker_v2`
**Invaders** — `Dwarf_Fighter`

That is 26 characters needing one map each.

## Missing normal *and* roughness — plain `pbr_material` imports

No ORM, no normal. These are the FBX imports that never got past diffuse.

`dark_fairy_worker`, `dark_fairy_elite`, `dark_fairy_minion`, `Undead_Worker`,
`Undead_Minion`, `Dwarf_v4`, `SK_OrcWorker_Pickaxe`, `SK_FungalWorker_Pickaxe`,
`SK_FungalWorker_Pickaxe_v4`

**Spiders** — `Blue_Tarantula_v3`, `Blue_Tarantula-v2`, `Karakurt`, `Peacock`,
`Tarantula`, `Spider-Yellow`. Source pack ships diffuse only; nothing to import.
`Argiope_v3` is done (derived maps, 13 Dec).

## Missing roughness only

`SK_MutantBoss`, `SK_OrcMinion`, `Elf_Archer_v2`, `Elf_Mage_v2`

## Nothing at all on the body material

`Cleric`, `Wanderer_Unreal`, `WarriorQueenUnreal`, `SK_MutantWorker_Pickaxe`,
`Mixamo/mixamo`, `Eva` (hair/lashes/brows only), `Medieval_Assassin_Girl`

`Paladin_v2` reports all three, but only because of one sub-material named `Dark`;
its `Guard_Material` and `Spear_Material` lack roughness alone. Check whether `Dark`
is meant to be a flat colour before treating it as a gap.

## Does the normal map exist on disk? (checked 13 Dec)

Checked `E:\Dungeon Core\imports\**`, `D:\DungeonCore\*.fbm` and the Fab packs.

**The CC export settings changed partway through the project.** Later exports carry
Normal + ORM; earlier ones carry only Diffuse + Metallic. The gap splits by export
vintage, not by character.

| Export carries a normal | Export has diffuse + metallic only |
| --- | --- |
| `Cleric`, `Paladin_v2`, `orc_minion`, `Orc_Worker`, `mummy_v1`, `mutant_boss` | `dark_fairy_boss_v1`, `dark_fairy_elite_v1`, `dark_fairy_Minion_v1`, `litch_v1`, `skeleton_v1`, `Zombie`, `Fungal_Minion`, `Fungal_Worker_v2`, `Fungal_Elegance_v1`, `mutant_worker_v2`, `elite_orc`, `Dwarf_v4`, `Undead_worker` |

### Importable now — the map exists, Unreal just does not have it

| Character | Source |
| --- | --- |
| `Fungal_Queen` | `imports/hi3d/Fungus/Fungal_Queen.fbm/Fungal_Queen_normal.png` |
| `SK_FungiInfestedKnight`, `Fungal_Knight_unreal` | `imports/fab/Fungal/Fungi_Infested_Knight/textures/fungi_infested_knight_Normal.jpg` |
| `Orc_Minion_Unreal` (body) | `D:/DungeonCore/orc_minion.fbm` — shields got their normal, the body did not |
| `Orc_Boss_unreal` (hair) | `imports/hi3d/Orcs/Orc-Boss/` |
| `fungal_Knight_v3` (armour slot) | `imports/fab/Fungal/Fungal_Knight.fbm/armor_Normal.jpg` |

### Needs a CC re-export — no normal map exists anywhere

The twelve `dark_fairy_boss_v*`, `dark_fairy_elite_v1`, `dark_fairy_Minion_v1`,
`litch_v1`, `skeleton_v1`, `Zombie`, `Skeleton_v2`, `Fungal_Minion`,
`Fungal_Worker_v2`, `Fungal_Elegance_v1`, `mutant_worker_v2`, `elite_orc`,
`Dwarf_Fighter`.

**This is not a generation job.** Re-export from Character Creator with Normal and ORM
enabled — the same settings that produced Cleric, Paladin_v2, mummy_v1 and mutant_boss.
A derived-from-diffuse normal is strictly worse than a real CC export wherever the
`.ccProject` still exists.

## What this changes about the plan

The job is far more uniform than v1 suggested. It is mostly **one missing normal map
parameter on 26 CC characters**, which is a parameter set on an instance — not an
import, not a material rebuild, and not a generation job. Whether the normal maps
exist on disk per character still needs checking folder by folder, but the Hi3D
`textures/` folders seen so far do carry `_normal`.

Second group is the nine plain-`pbr_material` imports, which need the full §3
import-and-wire from `pipeline/character-import-recipe.md`.

Only the six remaining spiders have no source maps anywhere.
