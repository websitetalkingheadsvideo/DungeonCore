# Difficulty

**Status:** proposed, not built (10 Dec 2026). Brainstormed with Claude; numbers below are a
starting point to react to, not balanced values. The card panel exists in `WBP_NewGame` as
`Frame_Difficulty` but is not wired to anything.

Difficulty is one of the five New Game card settings ([New Game.md](./New%20Game.md)). Saved with
the game.

## The problem this solves

**Difficulty** and **Randomness** were about to fight over the same levers. Randomness already owns
Hero-tier spawn rate and random-event roll frequency. If Difficulty also nudged those, there would
be two knobs doing one job and no way to reason about either.

The split:

- **Randomness = variance.** What *shape* the threat takes. Same weight, wider spread.
- **Difficulty = pressure.** How *heavy* the threat is.

## Decided

- **1 Paragon = 3 regular invaders, at every core level.** The ratio is fixed and does not drift as
  the core levels up.
- **Mixed parties are allowed**, and from core level 5 they are *required* — see the Paragon floor.
- **Core progression is 10 levels.**
- **Level 1 raid = 3 regulars or 1 Paragon. Level 10 raid tops out at 3 Paragons.**
- **Hidden invaders can be spotted.** `spot_hidden` is a new defender skill; the assassin kit
  needs a counter. See [Defender-AI.md](./Defender-AI.md).
- **No large all-regular crowds.** Once the budget reaches 6, a raid must include at least one
  Paragon. A budget of 6 is 2 Paragons or 1 Paragon + 3 regulars — never 6 regulars.

## Raid budget

A raid is sized as a **budget** in regular-invader units, not as a hand-authored party list.

- A regular invader costs **1**.
- A Paragon costs **3**.
- **Core level sets the budget** (the ladder below).
- **Randomness picks the composition** within that budget.
- **Difficulty offsets which rung is read** (see below).

Sizing by budget rather than by party list means the 3:1 ratio is arithmetic rather than something
to maintain by hand, and mixed compositions fall out on their own.

### Paragon floor

As the dungeon grows, the world stops sending mobs and starts sending its better people. Mechanically
this keeps big budgets from arriving as one unmanageable crowd in a corridor.

| Budget | Minimum Paragons |
| ---: | ---: |
| 2-5 | none |
| 6-8 | 1 |
| 9+ | 2 |

### Ladder

Compositions listed are the ones legal after the Paragon floor is applied.

| Core level | Budget | Legal compositions |
| ---: | ---: | --- |
| 1 | 3 | 3r · 1P |
| 2 | 4 | 4r · 1P+1r |
| 3 | 4 | 4r · 1P+1r |
| 4 | 5 | 5r · 1P+2r |
| 5 | 6 | 1P+3r · 2P |
| 6 | 6 | 1P+3r · 2P |
| 7 | 7 | 1P+4r · 2P+1r |
| 8 | 7 | 1P+4r · 2P+1r |
| 9 | 8 | 1P+5r · 2P+2r |
| 10 | 9 | 2P+3r · **3P** |

Level 5 is where the budget first reaches 6, so it is also where mixing becomes mandatory. The
repeated rungs (2-3, 5-6, 7-8) are deliberate: they give the player a level where their defences
out-pace the raid.

Two rungs outside the normal range exist only so the Difficulty offset has somewhere to go:

| Rung | Budget | Legal compositions | Note |
| --- | ---: | --- | --- |
| Floor | 2 | 2r | Easy at core level 1 |
| Ceiling | 11 | 2P+5r · 3P+2r | Hard at core level 10 |

## What Difficulty does

**Difficulty shifts which rung of the ladder the raid reads**, rather than multiplying the budget.
Multiplying lands on fractions (3 x 1.5 = 4.5); offsetting keeps every raid an integer budget on a
curve that was authored and balanced.

| Setting | Offset | At core level 1 | At core level 10 |
| --- | --- | --- | --- |
| Easy | one rung down | budget 2 | budget 8 |
| Normal | none | budget 3 | budget 9 (3 Paragons) |
| Hard | one rung up | budget 4 | budget 11 (3P + 2r) |

The ceiling rung matters: without it, Hard converges with Normal at max core level and the setting
quietly stops meaning anything in the endgame.

## What Randomness does here

Composition is **not** a difficulty lever, because 1 Paragon and 3 regulars are the same threat by
definition. It is a variance lever, and it belongs to Randomness.

- **Low Randomness** leans to the middle of the composition list.
- **High Randomness** reaches for the extremes of what the floor still allows.

This is what punishes a lopsided defence. A single-target trap shreds the lone Paragon and chokes
on a spread of regulars; an area trap does the reverse. The player has to cover both shapes without
the numbers ever going up.

**Proposed rule: Randomness is bounded by Difficulty.** High Randomness widens the spread around
whatever baseline Difficulty set; it never reaches past the next rung. Otherwise the two knobs
combine into raids that were never balanced for. (Precedent: RimWorld's most random storyteller
still cannot exceed the bounds the difficulty setting sets.)

## Defender AI

Spotting hidden invaders, cover-seeking, flank routing and what corridor shape teaches the player
moved to **[Defender-AI.md](./Defender-AI.md)**.

It matters here because it is the other half of the Randomness bet: the player digs their dungeon
without knowing whether the raid arrives as a regular crowd or Paragon-heavy, so corridor shape is a
standing wager on the composition roll.

## Open questions

- **The floor costs variety, and it bites.** Every rung from 5 up has exactly two legal
  compositions. If Randomness only ever picks between 2P+3r and 3P at max level, the player stops
  feeling the knob. Decide whether two options per rung is enough, or whether the floor should
  loosen at the top.
- **There is still a crowd at 1P+5r (budget 8).** If five regulars in one corridor is the thing
  being avoided, the floor wants a companion rule: max 4 regulars per party, with the overflow
  arriving as a second party down a different tunnel. The bodies still come, they just do not form
  a traffic jam.
- **Does Difficulty touch the economy too?** Genre precedent says yes and that it matters more than
  combat stats — Evil Genius 2's Easy mode changes the free worker hire rate rather than enemy
  numbers. Candidate levers here: mana regen rate and store prices. Not decided.
- **Raid frequency.** Time between raids is unassigned. It is pressure, not variance, so it belongs
  to Difficulty rather than Randomness — but it is not in the budget model above.
- **Party count.** Once a raid is a budget, it can be spent as one party or split across two or
  three entrances. Same weight, very different defensive problem. Could be a Difficulty lever at
  high rungs instead of adding more bodies to one corridor.
- **Is the ceiling rung spicy enough?** Budget 11 gives Hard one extra Paragon-equivalent over
  Normal at max level. A rung of 12 (4 Paragons) would make Hard's endgame a different fight rather
  than a slightly bigger one, at the cost of breaking "3 Paragons is the cap".
- **Locked or changeable?** The card saves Difficulty with the game, so it is currently locked at
  new-game time. Farthest Frontier and Manor Lords lock it; RimWorld and Evil Genius 2 let it move
  mid-game.

## Card art

`Frame_Difficulty` currently uses `T_Menu_Difficulty` at 1536 x 1024, three to six times the
resolution of the other four panel plates (250-504 px wide) and a different aspect ratio. There is
no matching cut-out in `Design/Reference Images/Menus`. It needs re-cutting to match, and
`Frame_MapSize` needs a plate made from scratch — it is currently a plain text header.
