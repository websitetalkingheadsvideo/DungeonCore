# The two fungal knights — which one is the character

14 Dec 2026. Written after a morning of material work went onto the wrong one.

## The short version

**The Fungal Elite is `Fungal_Knight_v2/fungal_Knight_v3`.** It is the one in
`L_MonsterTierGallery`, so it is the character. The other two knights are not.

| Asset | In gallery? | Source | Looks like |
| --- | --- | --- | --- |
| `Fungal_Knight_v2/fungal_Knight_v3` | **Yes — the Elite** | `imports/iClone/fungal_Knight_v3.fbx` | Pale/white armour, pale caps, decorated shield + sword |
| `SK_FungiInfestedKnight` | No | Fab-derived, rebuilt: `fungi_infested_knight_v2_100k.fbx` | Darker grey armour, **red** caps |
| `Fungal_Knight/Fungal_Knight_unreal` | No | `imports/fab/Fungal/Fungal_Knight_unreal.Fbx` | — |

All three are the same character at different stages of one rebuild, which is
exactly why they are easy to confuse. Per Andy (14 Dec 2026): the project started
from a **Fab asset that did not work**, so a new one was made. The file dates
agree — the Fungi Infested Knight work runs 7–9 Nov, `fungi_infested_knight_v3`
and the AccuRig export land 17 Nov, and `imports/iClone/fungal_Knight_v3.fbx`
(24 Nov) is the newest knight by a week. That last one is the remake, and it is
the one in the gallery.

No Fab pack metadata survives in the folder — no licence, readme or manifest —
because what is left is the rebuild: a `.blend` with five incrementals, a
`_PAINT.blend`, an `.iProject`, and an AccuRig export whose `.json` reads
`"Generation": "AccuRig"`. So nothing in Unreal is a raw Fab download, but the
line does descend from one. The giveaway
in a thumbnail is **cap colour**: the character has pale caps, the junk mesh has
red ones.

Supporting evidence they share an origin: `fab/Fungal/Fungal_Knight.fbm/armor_Diffuse.jpg`
and `fab/Fungal/Fungi_Infested_Knight/textures/fungi_infested_knight_BaseColor.jpg`
are both exactly 17,563,383 bytes.

## What the character actually needs

`fungal_Knight_v3` has three material slots — `pbr_material`, `pbr_material_0`,
`M_W01` (the weapon) — each with its own instance under
`Fungal_Knight_v2/Materials/fungal_Knight_v3/`. No sharing problem.

**All three sit on `Normal_Default`. It has no normal maps at all.** That is why
the armour reads flat and chalky-white instead of pitted metal.

The cause is export vintage, not a wiring mistake. `fungal_Knight_v3.fbx` ships
only:

    pbr_material_Diffuse.png     pbr_material_Metallic.png
    pbr_material_0_Diffuse.png   pbr_material_0_Metallic.png
    M_W01_Diffuse.png

Diffuse + metallic only, no normals — the same vintage problem behind the ~19
characters needing a CC re-export.

### The Fab pack's `armor_Normal.jpg` is NOT the fix — tested and rejected

`imports/fab/Fungal/Fungal_Knight.fbm/armor_Normal.jpg` looks like the obvious
answer. It is not. Imported and wired to the armour slot on 14 Dec 2026, then
compared against the same camera with it off: the map applies **soft organic
creasing across the smooth armour plates and streaks over the mushroom caps**,
with no plate edges, rivets or pitting. Classic misaligned normal. Reverted to
`Normal_Default`.

The map itself is fine — per-channel std R=7.7 G=8.3, against R=10.2 G=10.6 for
a known-good normal, so it carries real detail. It is simply authored for the
**Fab/CC UV layout**, and `fungal_Knight_v3` was re-baked through iClone onto
different UVs. Measured evidence, before the visual test agreed:

- `armor_Diffuse.jpg` vs the iClone atlas: background padding `(16,16,16)` vs
  `(0,0,0)`, coverage 68% vs 86%, island-mask IoU 0.61 (identical layouts run
  ~0.95+).
- The material is not switched off: `Normal/Bump Strength` and `Multiplier` are
  both 1, same as every working character.

**The real fix is a re-export from iClone / CC with Normal and ORM enabled** —
the same remedy as the ~19 characters in the old-settings group. Baking the Fab
normal onto the v3 UVs in Blender is the only other honest route.

### Which slot is which

From the iClone manifest `imports/iClone/fungal_Knight_v3.json` — provenance,
not guesswork:

| Slot | Mesh |
| --- | --- |
| `pbr_material` | `FungalKnight` — the body and armour |
| `pbr_material_0` | `FungalKnightShield` |
| `M_W01` | `SM_W01` — the sword |

Body and shield **share one diffuse atlas** (`pbr_material_Diffuse.png` and
`pbr_material_0_Diffuse.png` are byte-identical, md5 `3230641a6cfd…`), so one
normal map will serve both slots once a correct one exists.

## How the time got wasted

`pipeline/unused-asset-audit.md` already said `SK_FungiInfestedKnight` was not
in the gallery. That was read as "safe — not a gallery asset" rather than "not a
character," and a morning went into giving it its own material instance, its own
base colour and its normal map.

The check that would have caught it costs one call: render the candidate's
thumbnail and compare it to the gallery before starting. See
`.cursor/rules/gallery-is-canon.mdc`.

## Do not delete the skeleton

`SK_FungiInfestedKnight` owns `SK_FungiInfestedKnight_Skeleton`, and
`Fungal_Minion` and `Fungal_Worker_v2` — both gallery characters — run on it
(verified live, 14 Dec 2026). The mesh is a deletion candidate; the skeleton is
not, until those two are re-imported onto their own skeletons.

## Design docs were stale, and that is what caused this

`Design/Monsters.md` line 47 still listed the Fungal Elite as
`Fungal/SK_FungiInfestedKnight` — the knight that did not work — while the
gallery held `fungal_Knight_v3`. `Design/Future.md` line 74 recorded the same
superseded pick.

That stale line is the likely root of the wasted morning: it is the doc that
names the roster, so it pointed at a non-character. Both were corrected on
14 Dec 2026 with Andy's permission.

**When a design doc and the gallery disagree, the gallery wins** — and the doc
needs fixing, which takes express permission per
`.cursor/rules/design-docs-write-permission.mdc`.
