# Defender AI

**Status:** proposed, nothing built (10 Dec 2026). Grew out of the Assassin Girl kit and the
question of what a long straight hallway teaches the player.

Covers how defenders perceive, position and route. Raid sizing and the Difficulty / Randomness
knobs live in [Difficulty.md](./Difficulty.md); invader party behaviour in
[Invaders.md](./Invaders.md); grid and dig rules in [Map.md](./Map.md) and
[General.md](./General.md). Per-creature values are in
[Character-Sheets.md](./Character-Sheets.md) (`Data/character-sheets.json`).

## Intelligence and Wisdom do different jobs

Two perception-ish stats were doing one vague job. They split cleanly:

- **Wisdom = perception.** What a defender notices. Drives `spot_hidden`.
- **Intelligence = tactics.** What a defender does about it. Drives cover-seeking and flank routing.

| Family | Worker | Minion | Elite | Boss | Hero |
| --- | --- | --- | --- | --- | --- |
| Evil Fairies | 2/2 | 8/8 | 9/8 | 10/9 | 9/9 (The Fey) |
| Undead | 2/2 | 1/1 | 1/1 | 9/9 (Litch) | 6/6 (Sevarog) |
| Fungal | 2/2 | 1/1 | 1/1 | 1/1 | 9/8 (Queen) |
| Orcs | 2/2 | 2/2 | 2/2 | 2/2 | 4/6 (Narbash) |
| Spiders | 2/2 | 2/2 | 2/2 | 2/2 | 3/5 (Peacock) |
| Mutants | 2/2 | 1/1 | 1/2 | 2/4 | 2/4 (Rampage) |

*Int/Wis. Thresholds: `spot_hidden` at **Wis 8+**, cover and flanking at **Int 6+**.*

This gives the New Game family choice a consequence it did not have. **Smart families tolerate bad
architecture; dumb families punish it.** Pick Orcs and the dungeon layout has to be good, because
the monsters will not save the player from it.

## Spotting hidden invaders

**Assassin Girl** (`Invader.Assassin.Girl`) fights in and out: close, land one heavy Ambush strike
on a 12s cooldown, Vanish step out on a 6s cooldown, stay out of combat until she can line up the
next one. Between strikes she is a 43.8 HP body with a 7.5 autoattack. Without a way to catch her
mid-approach there is no counterplay — she either lands every strike for free or the player never
sees her at all.

So **`spot_hidden`**, a skill that lets some defenders see her while hidden.

### It is a passive, not a third ability

Abilities carry `DamageType`, `BaseDamage`, `CooldownSec` and `RangeUU`. A sense has none of those
and would sit in the array as a row of zeros. It belongs in `DefenderAI`, alongside `PackTactics`
and `FleeOnRaidIntel`. The schema does not restrict `DefenderAI` keys, so this needs no schema
change.

The two-ability cap is worth revisiting separately — a third **active** slot touches all 76 sheets
and every AI that picks abilities, and should be deliberate rather than a side effect of this.

### Who has it

Set in the data on four defenders, with `SpotRadiusUU` matched to each one's own primary-ability
range so sight matches reach:

| Defender | Family | Wis | `SpotRadiusUU` |
| --- | --- | ---: | ---: |
| Dark Fairy Matron (Boss) | Evil Fairies | 9 | 600 |
| The Fey (Hero) | Evil Fairies | 9 | 600 |
| Litch (Boss) | Undead | 9 | 520 |
| Dark Fairy Elite | Evil Fairies | 8 | 580 |
| Fungal Queen (Hero) | Fungal | 8 | 600 |

**The Dark Fairy Minion is deliberately excluded** despite its Wisdom 8. Give it to all fairy tiers
and Evil Fairies becomes a blanket hard-counter to stealth: picking that family deletes the assassin
outright. Elite and above keeps it something the player builds toward.

### Spiders are the exception

Wisdom 2 across the family, but a spider in a web is the most natural "I felt you move" creature in
the roster. Give them a **different** version: a spider spots her only while she stands in a
**webbed square**. Earned by placement rather than owned by a stat, and it gives `SM_Cobweb_01a` a
mechanical job beyond dressing.

### Every family needs an answer

Innate spotting covers only Evil Fairies, Undead and Fungal. Orcs, Mutants and Spiders would have no
counterplay at all, which is not an acceptable spread for something the player picks at New Game.

**Shard Sentinel** ([store_items.md](./store_items.md), row 8, 25 mana) is the fix — already in the
store with "Nothing yet" for behaviour. Detection fits the name, it is family-agnostic, and it gives
that item a purpose. **Scrying Lens** leans the same way; decide whether the two stack, the same
open question the Map Table has ([Store.md](./Store.md#open-questions-for-these)).

## Taking cover from what they cannot reach

### The reach gap is deliberate

Archers and mages are proposed to get **one long attack at 6 cells (1800 UU)** — see "What the
corridor teaches". Measured against what defenders can do about it:

| | Cells |
| --- | ---: |
| Proposed archer long shot | 6.0 |
| Max defender leash (Chase) | 4.0 |
| Typical Guard leash | 2.0 |
| Best defender ranged reach (Peacock) | 2.17 |

A defender under fire from 6 cells can see it perfectly well and still has nothing to do. **This is
the feature.** If defenders could jog out and kill the archer, the player answers with units and
never learns to answer with architecture. Do **not** raise the leash to close the gap — that just
lets archers kite defenders out of the rooms they are guarding.

### Hold, do not yo-yo

One rule for everyone regardless of Intelligence: **do not chase beyond leash into fire.** Today a
Chase defender runs to the end of its tether, snaps back, takes another hit and starts again. No new
field needed — the leash already defines the limit; the fix is not re-triggering the chase on every
hit.

### Threat propagation

A defender only knows it is under fire if the arrow hit *it*. Without propagation the room behaves
stupidly: the struck unit reacts, everyone else stands in the lane and waits its turn to bleed.

**Rule: a hit alerts every defender in the same room, and what propagates is the direction the shot
came from — the attacker's cell, not just "danger".**

Direction is the load-bearing part. Cover-seeking has to pick *which* cell breaks line of sight, and
that is meaningless without knowing where the shooter is. A bare "something hurt us" flag gives a
defender no way to choose a side of the corridor to step behind.

Scope is the **room**, not the dungeon. A global alert would have every monster on the map reposition
for one arrow. Raid-level intel already exists separately as `FleeOnRaidIntel` on workers, which is a
different signal — "a raid is coming" rather than "we are being shot from there, right now".

Propagation does **not** reveal hidden units. Being shot by Assassin Girl tells the room a strike came
from a direction; finding her is still `spot_hidden`.

### Cover-seeking (Int 6+)

Smarter defenders move to break line of sight — step behind a corner, out of the lane. Seven
defenders qualify: the three Dark Fairy tiers, The Fey, the Litch, Sevarog and the Fungal Queen.

**The re-engage trigger is the important half.** A defender that hides and stays hidden has removed
itself from the fight, which is worse than dying — the room stops defending and the party walks
through. Re-engage when the attacker **enters reach** or **advances past the defender's position**.

Done right this produces the good version: the defender waits *at the corner* and hits the archer
the moment it rounds it. A maze stops being only denial and starts **arming the defenders** —
corners become ambush posts.

And hiding is a **deferral, not a loss**. The archer spent its whole approach shooting at a corner
and now meets the same monster in a room, at melee range, with no lane to retreat down. Cover-seeking
trades damage taken for position.

## Flanking

**Pathing, not orders.** Weight cells that sit in enemy line of sight as expensive, and defenders
route around firing lanes on their own. If a loop exists they take it; if not, they eat the lane. No
commanding UI, and it reads as intelligence rather than micromanagement. Gated on Int 6+ like
cover-seeking.

**It needs loops to exist.** A single-path maze breaks line of sight but still delivers defenders
from one direction, so a party can simply hold the corridor. Flanking requires alternate routes
between areas.

**And the loop is also their bypass.** The cells dug to flank an archer are the same cells that let
invaders walk around a chokepoint. Same tension as straight-versus-maze, one level up — there is no
final correct dungeon, only a read on what is coming.

## Worked example: two minions and an archer

An Orc Minion and a Dark Fairy stand in a room. A corridor runs six cells to an archer with the
proposed long shot. The arrow hits the orc. Archer basic damage 16.5, roughly one shot a second.

**The orc (Int 2, 48 HP, 280 UU/s, Chase, leash 1200).** No cover-seeking. It charges. Six cells is
6.4 seconds away; it dies at about 2.8 seconds having covered 780 UU — **two and a half cells**. It
never reaches its own leash limit, let alone the archer. A healthy monster sprints down a corridor
and evaporates without landing a blow.

**The fairy (Int 8, 30 HP, Guard, leash 800, Ranged burst 550).** Two arrows kill her, and her reach
stops just past cell one and a half. She can neither answer nor survive answering. So she steps out
of the lane, and holds until the archer enters her 550 reach or walks past her corner — at which
point she is a caster at point-blank against something that spent the whole corridor shooting stone.

**Without threat propagation the fairy does not know the orc was shot**, stands in the lane, takes
the next arrow, and only then hides. The whole system reads as broken for want of one signal.

## What the corridor teaches

The dungeon teaches through its own geometry; no tooltip required.

1. **Straight hallway.** Archers and mages clear the room from down the hall. Learn to bend.
2. **Maze, single path.** Line of sight broken, defenders ambush at corners — but they arrive from
   one direction only, so a party holds the corridor.
3. **Maze with loops.** Defenders arrive from two sides and the archer is caught between.

What stops "mazes always win" is what mazes cost: more cells dug, so more mana; longer worker walks
to reset traps; slower defender response to a breach; and more corridor than the fog reveal covers.
Straight is cheap, fast and well-lit. Maze is expensive, slow and blind.

Since Randomness hides the raid composition ([Difficulty.md](./Difficulty.md)), the player is
betting their dig against a roll they cannot see. Straight corridors beat a melee crowd; mazes beat
a Paragon-heavy party with archers. **Corridor length is the player's standing wager on the
composition roll.**

**The lesson must be survivable.** If the first straight-hallway raid ends the run it is a loss, not
a teaching moment — which is part of what Easy's rung offset is for.

**Line of sight is the load-bearing piece.** If range is a plain radius, a corner blocks nothing,
the maze changes nothing, and none of the above is true.

## Fields

| Field | Type | Status |
| --- | --- | --- |
| `SpotsHidden` | bool | **in the data** on 5 defenders |
| `SpotRadiusUU` | number | **in the data**, 520-600 |
| `CoverSeeking` | bool | proposed, Int 6+ |
| `AggroStyle` | Guard / Chase / Stationary | existing; none of the three means "I cannot reach that" |
| `LeashRadiusUU` | number | existing, 300-1200 |

## Open

- **Spotting does what, exactly?** Reveal her to every defender in the room, break her out of hidden
  entirely, or just let that one defender attack her? The first makes a single spotter decide the
  fight.
- **Does she get a counter to the counter** — re-hide on a cooldown — or is being seen permanent for
  that raid?
- **Should invader `Caution` rise once she is spotted**, so the party pulls back too?
- **Too much competence in one family.** Cover-seeking plus `spot_hidden` lands on the same Evil
  Fairies units. They see the assassin coming *and* duck the archers.
- **Line of sight has to be cheap.** Spot checks, cover-seeking and per-cell path weighting all query
  the same thing. On a 49x49 map with a party of nine that is a lot of visibility tests per tick —
  it wants a cached visibility grid that updates when cells change, not raycasts on demand.
- **Invaders need an answer eventually.** Once defenders flank reliably, a competent party should
  post a rear guard or refuse to over-extend. That is `Caution` and `CohesionBias`, fields that
  already exist. Left as a known next step, or the player learns one lesson and never gets another.
- **How far does threat propagation carry?** Room-scoped is the rule, but a corridor is not a room —
  decide whether defenders strung along a tunnel alert each other, and whether it passes through a
  doorway.
- **How long is a defender's memory of the threat direction?** Without decay it hides forever against
  an archer that left ten seconds ago.
- **Does `spot_hidden` feed propagation?** One fairy seeing the assassin could hand the direction to
  the room, which may be the same "one spotter decides the fight" problem noted above.
- **Can a 6-cell shot hit the core?** The core chamber is 3x3, so a shot from the corridor mouth
  reaches clean across it. If the core is a valid target at range, a straight hallway to the chamber
  is not just dangerous but lethal.
- **Archer long attack is not in the data yet.** 6 cells / 1800 UU is proposed, not set.
