# Texture audit — first full pass, 13 Dec 2026

> **WITHDRAWN — the method was wrong. Do not trust the "complete" counts.**
>
> This pass resolved every MaterialInstance to its parent Material and audited the
> parent. For CC characters that parent is one shared Reallusion master shader whose
> graph holds only placeholder samples (`Black`, `White`, `Normal_Default`), so most
> of the roster was audited against a template and wrongly reported complete.
> Spot checks afterwards found `Fungal_Minion`, `litch_v1`, `Zombie` and
> `Orc_Minion_Unreal` all with **no normal map**, and the orc weapons with
> **base colour only**.
>
> The gaps listed below are still real — they came from plain `pbr_material`
> Materials, which the method does read correctly. The report under-counts the
> problem; it does not invent one.
>
> Correct method is now in `.cursor/skills/texture-audit/SKILL.md`: read
> `TextureParameterValues` on the instance, and for plain Materials check the node
> class driving each output. Re-run before acting on any "complete" verdict.

Phase A of the `texture-audit` skill. **Nothing was changed.** Read by material
wiring (`MP_BaseColor` / `MP_Normal` / `MP_Roughness`), not by counting texture
assets, so "missing" here means no expression drives that output.

Required set: **D, N, R**. AO / metallic / height are listed but never counted
as a gap.

## Scope and what was excluded

| | |
| --- | --- |
| Meshes in `/Game/Monsters` + `/Game/Invaders` + `/Game/Props` | 973 |
| Audited after exclusions | 275 |
| Excluded | Paragon packs, `/Skins/` variants, Hollow Walker, FleshMutantMonster, Character_001, `_AnimImport*` |

**Why the exclusions.** A first pass over everything ran at ~3 s/mesh (over an
hour) and, worse, flagged Sevarog and all three Fey skins as missing all three
maps. That is a **false positive**: Paragon materials drive `MP_MaterialAttributes`
rather than the individual outputs. The audit now checks that output first and
treats a material-attributes material as complete. Any future sweep must keep
that check or it will libel every well-built material in the project.

## Characters — 150 audited, 77 complete

### Gap is real and the maps exist on disk → import + wire

Full Hi3D/Firefly sets (`_ao _diffuse _edge _height _metallic _normal _smoothness`)
are sitting in each character's own `imports/hi3d/.../textures/` folder. Same
cause as Toad Paladin: the CC export only carried diffuse + normal.

| Character | Missing in Unreal | Source on disk |
| --- | --- | --- |
| `Invaders/Wanderer/Wanderer_Unreal` | BaseColor, Normal, Roughness | full set |
| `Invaders/Warrior_Queen/WarriorQueenUnreal` | BaseColor, Normal, Roughness | diffuse, height, metal, normal (no smoothness) |
| `Invaders/Thelma/Invader_Thelma` | BaseColor, Normal, Roughness | 71 maps in `.fbm` |
| `Invaders/Elf-Archer/Elf_Archer_v2` | Roughness | full set |
| `Invaders/Elf-Mage/Elf_Mage_v2` | Roughness | diffuse, metal, normal |
| `Invaders/Dwarf/Dwarf_v4` | Normal, Roughness | diffuse, metal |
| `Invaders/Paladin/Paladin_v2` | Normal, Roughness | 59 maps in `.fbm` |
| `Monsters/Undead/Mummy_v2/Mummy_v2` | BaseColor, Normal, Roughness | 41 maps in `.fbm` |
| `Monsters/Mutants/Boss/Mutant_Boss` | BaseColor, Normal, Roughness | 42 maps in `.fbm` |
| `Monsters/Mutants/MutantBoss/SK_MutantBoss` | Normal, Roughness | as above |
| `Monsters/Undead/Worker/Undead_Worker` | Normal, Roughness | — check `D:\DungeonCore` |
| `Monsters/Undead/Minion/Undead_Minion` | Normal, Roughness | diffuse, metal |
| `Monsters/EvilFairies/Worker/dark_fairy_worker` | Normal, Roughness | diffuse, metal, normal |
| `Monsters/EvilFairies/Minion/dark_fairy_minion` | Normal, Roughness | diffuse |
| `Monsters/EvilFairies/Elite/dark_fairy_elite` | Normal, Roughness | diffuse |
| `Invaders/Cleric/Cleric` | BaseColor, Normal, Roughness | `textures/` folder is empty of maps |
| `Invaders/Eva/Mesh/SK_Eva` | Normal, Roughness | bought pack |

**Toad Paladin is already done** (13 Dec) and is the worked example.

### Spiders — all eight, Normal + Roughness

`Argiope_v3`, `Blue_Tarantula_v3`, `Blue_Tarantula-v2`, `Karakurt`, `Peacock`,
`Spider-Yellow`, `Tarantula`. These came from `imports/blender/*.fbx`, not Hi3D,
so the source maps are wherever the original pack put them — needs a look before
anything is promised.

### Probably ignore

- `**/Rigs/*_Face`, `**/Rigs/*_Body` (mummy, Mummy_v2, Mutant_Boss, Thelma) — CC
  rig preview meshes, not the characters themselves.
- `Invaders/Dwarf/*_Motion` — animation-import leftovers, no material at all.
- `Medieval_Assassin_Girl/Meshes/mech_separate/*` (30 meshes) and
  `Knight2/Mesh/Parts/*` (4) — modular pack pieces that take materials at
  assembly. `NO-MATERIAL` is correct for them, not a fault.

## Store items and props — 125 audited, 18 complete

### Your own store items — all missing Normal + Roughness

`spore_generator`, `beam_trap`, `gravity_well_trap`, `LootBait`,
`mana_generator`, `mirror_pillar`, `Monster_Generator_v2`, `PlateTrap`.

Maps on disk exist for **Crystal Barricade**, **displacement glyph enter/exit**
(`_ao, diffuse, height, metal, normal`) and **Monster Generator** (diffuse,
metal). The rest have no source maps found.

**Two are also missing an emissive input** — `spore_generator` and `LootBait` —
which breaks the theme-tint rule for store props. `mirror_pillar`,
`beam_trap`, `gravity_well_trap`, `PlateTrap`, `mana_generator` and
`Monster_Generator_v2` do have one.

### `StoreItems/Staging/` — 21 items, nothing wired at all

`Alarm_Chime`, `Crystal_Barricade`, `Decoy_Core`, `Displacement_Glyph_Enter`,
`Displacement_Glyph_Exit`, `Drag_Lattice`, `Entrance`, `Gravity_Well_Trap`,
`Ley_Conduit`, `Loot_Bait`, `Mana_Reservoir`, `Mending_Node`, `Mimic`,
`Mirage_Veil`, `Mirror_Pillar`, `Prism_Beam_Trap`, `Resonance_Plate_Trap`,
`Scrying_Lens`, `Shard_Sentinal`, `Siphon_Font`, `Spore_Generator`,
`Unshackled_Golem` — all missing BaseColor, Normal and Roughness.

**Several duplicate items that already exist textured outside Staging.** Before
treating any of these as needing generation, settle whether `Staging/` is a raw
import area to be consumed and deleted, or the live home for the new items from
`Design/Store.md`. That question decides whether this is a 21-item texture job
or a cleanup.

### Your weapons — Normal + Roughness

`WarHammer`, `Short-Sword`, `long-sword`, `dagger`, `Battle-Ax`, `Quiver`,
`Pickaxe-Small`, `Pickaxe-large`, `SM_FungalAxe_Mushrooms` (Roughness only),
`Loot/SM_TreasureChest_PBR`, `Clothes/viking`. No Hi3D source folders found for
these — needs a look.

## Characters not yet in Unreal but with full map sets ready

`imports/hi3d/Denizens/`: **Bandit1, Deserter, Ghost, Golumn, Hatchling** each
have the complete 8-map set. Nothing to generate when they import — just follow
§3 of the import recipe.

## Suggested order

1. **The gallery characters with maps on disk** — fairies, mutants, undead,
   Wanderer, Warrior Queen, Thelma, Paladin. Pure import + wire, no spend.
2. **The two store items missing emissive** — theme tint is broken there now.
3. **Decide what `StoreItems/Staging/` is** before anything else in it.
4. **Spiders and weapons** — find the sources first; only what has no source
   anywhere goes to `ai-texture-generator`.

Nothing in this report needs generation until step 4, and possibly not then.
