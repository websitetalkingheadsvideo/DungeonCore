---
name: ai-texture-generator
description: >-
  Generate seamless tileable PBR textures for Dungeon Core via fal.ai
  (FAL_KEY in .env). Agent writes the prompt, generates, saves
  T_{Name}_D-vN.png to imports/textures/, waits for approval, then derives
  N/R/AO maps and imports to /Game via Unreal MCP. One material per run.
  Use for seamless texture, tileable material, pbr texture, normal map,
  wall/floor/skin/metal/stone texture, material for a mesh.
---

# AI texture generator (Dungeon Core)

Produces **seamless tileable 2048×2048 PBR maps** for meshes and environments. **One material per run** unless the user names a queue.

**Not this skill:** Finding out which characters or props are missing maps, and filling gaps from maps that already exist on disk → [texture-audit](../texture-audit/SKILL.md) — run that first, it is what decides whether anything needs generating at all. HUD icons → [store-icon-pipeline](../store-icon-pipeline/SKILL.md) (512×512, Firefly). Character skin tint/finish on an existing material → the CC skin-family recolor flow. 2D concept refs → [firefly-character-prompt](../firefly-character-prompt/SKILL.md) / [firefly-store-item-prompt](../firefly-store-item-prompt/SKILL.md). **Firefly stays the tool for anything the user generates by hand; fal is for textures the agent generates.**

**Loop policy (user choice):** After step 6, **stop**. Name what is next; wait for **"next"** or a material name — do not auto-start the next texture in the same turn.

## Roles

| Who | Does what |
| --- | --- |
| **Agent** | Prompt, fal call, download draft `-vN`, tiling check, present for approval, derived maps + Unreal import after **approve** |
| **User** | Approve or send revision notes; confirm the `/Game` bucket when ambiguous |

## Workflow (required order)

1. **Inventory** existing textures and packs — do not generate a duplicate
2. **Write the prompt** (+ negative prompt) and show it in chat
3. **Generate + download** → `imports/textures/T_{Name}_D-vN.png`
4. **Tiling check** → report seams
5. **Present for approval**
6. **If approved** — derived maps + `/Game` import via Unreal MCP
7. **Name next** — wait for user

Do not import to Unreal before explicit approval.

---

## Step 1 — Inventory first

Per [dry-reuse-before-new.mdc](../../rules/dry-reuse-before-new.mdc) and [asset-library-first.mdc](../../rules/asset-library-first.mdc), **list in chat** before generating:

- Existing files in `imports/textures/` and the target `/Game` folder
- Any library pack material that already fits — run [asset-library-lookup](../asset-library-lookup/SKILL.md) first

A Fab pack texture that is 80% right beats a generated one. Say so and let the user choose.

## Step 2 — Prompt

Structure:

```
seamless tileable texture of [material]: [surface detail], [condition/age],
[color], flat overhead view, even flat lighting, square format, [style]
```

**Style:** match the project — `photoreal PBR, game-ready` for props/environments, `hand-painted stylized fantasy` only when the user asks.

**Always include:** `seamless tileable`, `flat overhead view`, `even flat lighting`, `square format`.

**Negative prompt** (send every time — this is what kills the usual failures):

```
shadows, highlights, specular glare, perspective distortion, vignette,
border, frame, watermark, text, 3d render of an object, scene, horizon
```

**Condition keywords:** `pristine, lightly weathered, heavily worn, ancient, rust-pitted, moss-covered, soot-stained, damp, dusty, slime-coated`

**Category cues:**

| Category | Say this |
| --- | --- |
| Stone / dungeon wall | cut pattern, mortar joints, cracks, crevice grime |
| Metal | brushed vs cast, oxidation, scratch direction |
| Organic / flesh | pore scale, veining, moisture, irregularity |
| Fungal | cap grain, gill structure, bioluminescent speckle |
| Wood | grain direction, knots, finish |
| Dirt / cave floor | pebble scale, wetness, debris |

## Step 3 — Generate + download

Key is `FAL_KEY` in `.env` (repo root). **Never print the key value** — reference `$FAL_KEY`.

Default model: `alibaba/qwen-image-3/text-to-image` (2048 square, supports `negative_prompt`). Fallback: `fal-ai/flux/dev`.

Synchronous call (fine for single images):

```bash
curl -s -X POST https://fal.run/alibaba/qwen-image-3/text-to-image \
  -H "Authorization: Key $FAL_KEY" \
  -H "Content-Type: application/json" \
  -d '{
    "prompt": "seamless tileable texture of a medieval dungeon stone wall: rough-hewn grey blocks, dark mortar joints, hairline cracks, green moss in lower crevices, flat overhead view, even flat lighting, square format, photoreal PBR game-ready",
    "negative_prompt": "shadows, highlights, specular glare, perspective distortion, vignette, border, frame, watermark, text, scene, horizon",
    "image_size": { "width": 2048, "height": 2048 },
    "num_images": 1,
    "output_format": "png",
    "enable_prompt_expansion": false,
    "seed": 12345
  }'
```

- **`enable_prompt_expansion: false`** is required — the LLM rewrite adds scene framing and breaks tiling.
- **`seed`** — record it; reuse it for variants of the same material family.
- Response: `{"images":[{"url":"https://..."}],"seed":N}`.

Download to the versioned path (never overwrite — [reference-images-versioning.mdc](../../rules/reference-images-versioning.mdc)):

```bash
curl -s -o "imports/textures/T_{Name}_D-v1.png" "<images[0].url>"
```

**Long jobs:** for batches use the queue endpoint `https://queue.fal.run/...`, poll `.../requests/{request_id}/status`, fetch `.../requests/{request_id}`. Probe at **30–60 s**; abandon and report at **5 minutes** per [long-running-process-cap.mdc](../../rules/long-running-process-cap.mdc). No retry loops.

### Naming

| Map | Suffix | Example |
| --- | --- | --- |
| Diffuse / albedo | `_D` | `T_DungeonStone_D.png` |
| Normal | `_N` | `T_DungeonStone_N.png` |
| Roughness | `_R` | `T_DungeonStone_R.png` |
| Ambient occlusion | `_AO` | `T_DungeonStone_AO.png` |
| Height / displacement | `_H` | `T_DungeonStone_H.png` |
| Overlay / mask | descriptor | `T_MutantFlesh_Mottle.png` |

Drafts carry `-vN` (`T_DungeonStone_D-v2.png`); the canonical name drops it only at step 6.

## Step 4 — Tiling check

AI output is **not** reliably seamless. Offset the image 50% and look at the centre cross:

```bash
python -c "
from PIL import Image, ImageChops
import sys
p=sys.argv[1]; im=Image.open(p); w,h=im.size
ImageChops.offset(im,w//2,h//2).save(p.replace('.png','_tilecheck.png'))
" "imports/textures/T_{Name}_D-v1.png"
```

(`pip install pillow` if missing. Write `*_tilecheck.png` to `tmp/`, not `imports/textures/`.)

Report honestly: **seamless**, **minor seam (fixable by clone/offset repair)**, or **not tileable — regenerate**. Do not pass a seamed texture to step 6.

## Step 5 — Present for approval

In chat, per [markdown-local-links.mdc](../../rules/markdown-local-links.mdc) and [deliverable-links.mdc](../../rules/deliverable-links.mdc):

- [texture draft](<imports/textures/T_Name_D-v1.png>) — `imports/textures/T_Name_D-v1.png`
- Tile-check verdict, one line
- Seed + model used
- Ask: **approve**, **revise** (prompt notes / new seed), or **stop**

### Step 5b — Revise

New `-vN` every pass. Never overwrite a prior draft or the canonical file.

## Step 6 — If approved, add to project

1. **Canonical diffuse**

```powershell
Copy-Item -Force "imports/textures/T_{Name}_D-v1.png" "imports/textures/T_{Name}_D.png"
```

2. **Derived maps** — generate the `_N` / `_R` / `_AO` / `_H` from the approved `_D` (Blender bake or an Unreal normal-from-height node). **Do not ask fal for a normal map directly** — image models return a blue-ish picture, not a valid tangent-space normal.

3. **Unreal import** — bucket by [content-folder-layout.mdc](../../rules/content-folder-layout.mdc):

   | Use | Destination |
   | --- | --- |
   | Monster family skin | `/Game/Monsters/<Family>/Textures` |
   | Prop / weapon | `/Game/Props/<Prop>/Textures` |
   | Environment, wall, floor | `/Game/Environments/<Pack or Biome>/Textures` |
   | Invader character | `/Game/Invaders/<Name>/Textures` |
   | HUD | `/Game/UI` — but that is [store-icon-pipeline](../store-icon-pipeline/SKILL.md)'s job |

   `Content/Materials` and `Content/Generated_Materials` are **not** in the allowlist — do not add there without explicit user approval.

   Import via Unreal MCP (`replace_existing` on reimport). Stop PIE first. Set the `_N` asset's compression to **TC_Normalmap** and `sRGB = false` on `_N` / `_R` / `_AO` / `_H`; `_D` keeps sRGB on.

4. **If Unreal MCP is down:** report in the first paragraph and **stop** — [mcp-down-stop.mdc](../../rules/mcp-down-stop.mdc). No loose PNGs copied into `Content/` by hand.

5. Link deliverables: canonical PNGs + the `/Game` paths.

## Step 7 — Next

Name the next material. Wait for the user.

---

## Checklist template (agent)

```
- [ ] Step 1 inventory shown (imports/textures + /Game + library packs)
- [ ] Step 2 prompt + negative prompt in chat
- [ ] Step 3 generated; saved T_{Name}_D-vN.png; seed recorded
- [ ] Step 4 tile check run; verdict reported
- [ ] Step 5 presented; user decision
- [ ] Step 6 canonical + derived maps + /Game import (post-approval only)
- [ ] Step 7 next material named; waiting for user
```

## Pitfalls

- **Baked lighting** — shadows or highlights in the albedo double up under UE lighting. Negative prompt plus "even flat lighting" every time.
- **Perspective** — any angled shot cannot tile. "Flat overhead view" is mandatory.
- **Non-square** — always pass explicit `width`/`height`.
- **Prompt expansion** — leave it off, see step 3.
- **Asking for all PBR maps in one call** — generate `_D` only, derive the rest (step 6.2).
- **Resolution** — 2048 for tiling materials. 512 is icon territory, not this skill.

## References

- fal queue + inference API: https://fal.ai/docs/api-reference/inference-api
- Model schema: https://fal.ai/models/alibaba/qwen-image-3/text-to-image/api
- Existing texture examples: `imports/textures/`
- Original vendor-library version of this skill: [SKILL.original.md](SKILL.original.md)
