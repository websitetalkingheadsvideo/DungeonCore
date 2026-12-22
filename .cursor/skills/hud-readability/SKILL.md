---
name: hud-readability
description: >-
  Diagnose and fix a Dungeon Core HUD, store panel, or menu that reads badly —
  "UI is cluttered", "looks like a website", "text is tiny", "can't see what
  I'm buying", "button keeps moving", "controller doesn't work", "focus
  jumps", "can't tell if I hit". Use for readability, focus order and layout
  at real play size. Not for making or importing icon art.
---

# HUD readability

Diagnostic skill for screens that are already built.

Icon production lives in
[store-icon-pipeline](../store-icon-pipeline/SKILL.md) — do not generate or
import art here. Store item content lives in `Design/Store.md`.

## The one-frame test

Capture a **busy** frame from real play. Hide every word on it. Then ask:

1. Can you spot the threat?
2. Can you tell where to act?
3. Can you tell what the last input changed?

Whichever fails, fix that first. Everything below is secondary to it.

## Cut before showing

- Keep the playfield dominant. Replace dashboard panels, equal-weight cards and
  stat tables with **one** clear action. Show each piece of state once. Teach at
  first use. Move detail to an inspect view.
- Draw **one** icon family. Pair color with shape so it survives colorblindness
  and a dark room. Echo the same mark on a state and its repair. Fill a ring for
  cooldown. Warn on the floor before impact. Use short verbs, counts and input
  glyphs.
- Let the player choose on the **picture** of the thing, not a row of names.
  Fix slot sizes, reserve selection space, scroll the overflow. Cut content
  before shrinking type.

## Field notes

- **"Looks like a website" / "screen is too busy" / "too much text"** — name the
  player's current decision out loud. Hide headings, hints and repeated counts.
  Restore only what changes *that* decision. Try it with tips hidden.
- **"Can't see what I'm buying" / "just a list of names"** — in the store panel
  show the item face, its cost, and the change against what is already placed,
  on focus. Hover previews, press selects. Keep sell and place separate. Test
  with a locked item, an unaffordable item, and the longest name in the last
  slot.
- **"Button keeps moving" / "Continue is off screen"** — put the longest label
  on the fullest card. Reserve the footer and scroll the list above it. In one
  documented playtest a long reward label moved the primary button 54 px only
  when every slot was filled. Cycle the fullest card, the shortest, and the
  empty state and confirm the confirm target never moves.
- **"Controller doesn't work" / "focus jumps" / "lose focus on Back"** — send
  real button-down and release through the window for every binding; triggering
  an action by name hides a missing input mapping. Start with no mouse
  movement. Navigate to the last slot, confirm, press Back, switch device, and
  check the highlight matches the next press. A modal must consume its own
  closing press so it never reaches the scene below.
- **"Can't tell if I hit"** — show a flinch, a health change, or a brief Block,
  clear of wherever the pointer or finger sits. Compare muted frames before
  contact, at impact, and after recovery. Try rapid hits **and** misses.
- **"Text is tiny" / "can't read the HUD"** — check at the smallest supported
  window at actual size, not scaled up on a large monitor. Match the real font,
  language and viewing distance. Check a short 16:9 window for a clipped footer
  even if the dev display is 16:10.
- **"Overwrite a save" / "which save is which"** — a slot needs a recognizable
  scene, progress and time. Protect autosaves. Open the overwrite confirmation
  with **Cancel** focused and highlighted. Test on disposable saves and confirm
  the original still loads.
- **"Dialogue covers things" / "can't see who's talking"** — keep the speaker
  visible. Page a long line at a phrase break. Hide competing prompts until
  control returns. Confirm advancing the last line cannot also accept the first
  choice.
- **"Tutorial is too long" / "stuck in the tutorial"** — highlight the real
  control at its first useful moment, give one line, let the player do it. Skip
  completed steps. If the target disappears, release input immediately.

## Verify in play

Focus a safe action — browsing must never accept. Reach the last choice by pad
and by keyboard. Match glyphs to the actual device. Try the empty state and the
full state with the longest label on the smallest target.

Report which inputs and which sizes you tested, and which you only simulated. A
resized editor window demonstrates fit only; it does not prove input behavior.
