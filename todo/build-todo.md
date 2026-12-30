# Dungeon Core: what is left to build

Scanned 25 Dec 2026 from the design docs, the plans in `todo/`, `TODO.md`, the C++ and the live Blueprints.
Where a doc and the build disagreed, the build won. Nothing here was play-tested during the scan.

Updated 29 Dec 2026: `[x]` marks items built in the new C++ subsystems / overlay UI and, where noted, verified in
Autopilot play. Unchecked = not built yet, or built but not yet confirmed in play (noted inline).

**Tags:** `[NEW]` nothing exists yet. `[PART]` some of it exists. `[DECIDE]` needs a choice from Andy first.

## The short version

You can dig, find hidden places, place items, buy monsters, save and load. Nothing can attack the dungeon yet,
so nothing can be won or lost. Combat, invaders and core health come first because most other systems wait on them.

---

## 1. The fight (build first)

- [x] `[NEW]` **Core health and game over.** The core has no health. Add damage, a health bar, a lose screen and restart. (verified in play)
- [x] `[PART]` **Combat.** Health, damage, attack, death. The numbers are drafted for 30 defenders and 47 invaders in
      `Data/character-sheets.json`, and the C++ sheet parts exist, but the dungeon does not use them.
- [ ] `[NEW]` **Combat animations.** Hook up attack, hit and death for monsters and invaders. Only idle and walk play in the game today. (still procedural lunge/hit/fall only; invader rigs ship idle clips only)
- [x] `[NEW]` **Invaders in the dungeon.** Spawn at an open entrance, walk to the core, attack, retreat. `IsBreachOpen` is ready for this. (verified in play)
- [x] `[NEW]` **Raids.** Timer, warning, start and end. First raid is always Common, never Paragon. (verified in play)
- [x] `[NEW]` **Raid sizes** by core level and Difficulty (design: `Design/Difficulty.md`).
- [x] `[NEW]` **Raid lock.** No digging, store or worker jobs while invaders are inside. (verified in play: sell/move/events refused)
- [x] `[NEW]` **Basic defender AI.** Notice, chase, guard, give up. (verified in play: notices, chases, kills, returns home)

## 2. Economy and growth

- [x] `[NEW]` **Core levels 1-10 and XP.** Unlocks deeper levels, raid scaling, bosses and mana income.
- [ ] `[NEW]` **Absorb the dead** for mana or essence, and to unlock new monsters and traps. (done: absorb for Mana + XP, verified; unlock-by-absorb not built)
- [x] `[NEW]` **Powered rooms.** Rooms on or off, with glowing ley lines. The Ley Conduit and Spore Generator need this. (verified in play)
- [x] `[NEW]` **Reputation.** Too deadly brings armies, too easy starves the core.
- [ ] `[NEW]` **Store unlocks.** Every item is open from the start.
- [x] `[NEW]` **Sell, move or remove placed items.** Removal works only from the debug console. (verified in play)
- [x] `[PART]` **Worker XP.** The jobs exist; the XP does not.
- [x] `[DECIDE]` Is essence separate from mana? The docs use both; the game only has mana. (decided: Mana is the only currency)

## 3. Store items

**Working (5 of 18):** Monster Generator, Mana Generator, Map Table, Entrance, Mana Reservoir (adds 25 to the mana limit).

### In the store, but do nothing yet

- [x] Resonance Plate Trap (the tutorial's first trap)
- [x] Prism Beam Trap, then Mirror Pillar, which bends its beam
- [x] Gravity Well Trap
- [x] Drag Lattice (slows invaders)
- [x] Spore Generator (sleep)
- [x] Loot Bait
- [x] Ley Conduit (verified in play: powered room + glow)
- [x] Siphon Font
- [x] Unshackled Golem: model is imported, but the store still places a plain block (real model now placed)
- [x] Shard Sentinel: same (real model now placed)
- [x] Runaway Cart Trap: also needs rails, and still places a plain block (cart trap works; rails not built yet)
- [x] Stair: places, but leads nowhere until deeper levels exist (Descend Stair / strata 4-7-10)
- [x] Mana Reservoir: spill its mana when broken

### Model made, not in the store yet

- [x] Mimic (verified in play: place / sell / move)
- [x] Crystal Barricade
- [x] Alarm Chime
- [x] Mending Node
- [x] Scrying Lens
- [x] Displacement Glyph (enter and exit pair)
- [x] Mirage Veil
- [x] Decoy Core

### Store polish

- [x] Show the real model while dragging, not a plain block
- [x] Trap reset by workers between raids (traps reset at raid end)
- [ ] Mimic icon: add the tooth seam so the player can tell it from Loot Bait

## 4. Map and hidden places

- [x] `[PART]` **Deeper levels** at core levels 4, 7 and 10. The generator is written, but there is no way to view or dig them. (unlocks at core 4/7/10; Stair + Descend Stair + stratum switch)
- [ ] `[PART]` **Dark Cathedral:** ghosts wake and workers cleanse it (approved 26 Dec); the choir and consecrated ground do not exist
- [ ] `[NEW]` **Bandit Camp:** the bandits come back
- [ ] `[PART]` **Infested Cave:** hatching works; clutch warning, take an egg and biomass creep do not exist
- [ ] `[PART]` **Gollum:** he hunts, but nothing can fight or kill him, and he does not steal
- [ ] `[NEW]` **Lake, Vein of Ore and Waterfall events**
- [ ] `[NEW]` **Biome breaches:** break into another biome's pocket and fight what lives there
- [ ] `[NEW]` **Doors and archways** between rooms, one style per theme
- [ ] `[NEW]` **Mountain exterior** (Andy's to make)
- [ ] Play checks still open: the three map sizes, distances on Small, fog in cinematic view
- [ ] Look at the fog hint fix from 25 Dec

## 5. Random events

- [x] `[PART]` **Event effects.** The timer, dice roll and announcement work, but no event does anything. Only 3 placeholder events are loaded.
- [x] `[NEW]` **Load the real pool:** 36 general events and 22 place events are designed. (58 rows loaded, confirmed in log)
- [x] `[NEW]` **Dungeon Tier 0-4,** so young dungeons get gentler events
- [x] `[NEW]` **Choice window** for events that ask the player something (verified in play)
- [x] `[NEW]` **Clickable map marker** and a key to snap the camera back (verified in play: Go to Marker)
- [x] `[NEW]` **Turn events off** during the tutorial and raids. The switches exist; nothing flips them. (verified in play: blocked during raid)
- [x] `[NEW]` **Event visuals:** gas, flood, ice, spores and others (persistent AEmitter spawned in UpdateEventVisual for the open event, one-shot burst on accept; verified in play, Emitter_0 observed)
- [ ] `[NEW]` **Denizens in play.** Most models are done. Only Gollum has behavior.

## 6. Smarter behavior (after basic combat)

- [x] Invader parties: stick together, learn from traps, get greedy for loot (built in C++: party formation hold/catch-up near the core, routes around learned trap cells, lured by Loot Bait, Mirage Veil and Decoy Core; not yet confirmed in play)
- [ ] Defenders: spot hidden invaders, take cover, flank
- [x] Special powers for every monster and invader (6 defender family powers + Paragon Doom Slam; War Cry verified in play)
- [ ] Workers: job queue, safe rooms, fleeing, being killed by invaders
- [x] Difficulty: saved with the game, but nothing in the dungeon changes with it yet (raid size multiplier + spawn scaling)
- [ ] Fey: let the player choose which fairy appears

## 7. Start, tutorial and Will

- [x] `[NEW]` **Start screen** (Continue, New, Load, Options). The game opens straight on New Game. (verified in play)
- [x] `[NEW]` **New Game transition:** core flare, wall shatter, camera flying in
- [x] `[NEW]` **Tutorial:** 13 steps, with skip (verified in play: Skip Tutorial)
- [x] `[PART]` **Will.** His text box works for store refusals. Still to do: his wisp effect, intro, FAQ, hints and message log. (all done: wisp, hints, message log, Will intro panel with "I am ready", and the Ask Will FAQ panel on the Will FAQ HUD button - intro + FAQ verified in play)
- [x] `[NEW]` **Core color picker** (verified in play: Azure -> Violet)
- [ ] New Game card art for Difficulty and Map Size

## 8. Sound, screens and release

- [x] `[PART]` **Sound.** I found one alert sound. Still to do: music, digging, traps, combat, monsters, menus. (done: looping menu + dungeon music driven by Music Volume, UI click and digging SFX hooks, plus trap/combat/monster/event/level-up SFX; music tracks + Music Volume option + button clicks verified in play, digging and sound output not individually observed)
- [x] `[PART]` **Settings:** key remapping and separate music and effects volume
- [x] `[NEW]` **Inspect sheet in the dungeon.** It works in the gallery only.
- [x] `[NEW]` **In-game debug console window.** The commands work already.
- [ ] `[NEW]` **Speed and packaging pass:** a full dungeon with a raid, then a build that runs outside the editor

## 9. Art and cleanup

- [ ] Normal maps: 26 characters were missing one on 13 Dec. Recheck against the gallery first, since old models were deleted since.
- [ ] Zinx (cleric): no folder in the project under `Invaders`, though an older list marks it done. Toad Paladin is in.
- [ ] Mutant family: one shared skin color
- [ ] Gollum: body and loincloth material
- [ ] Bat roost, rat nest, and mine rails with cart
- [ ] Object sizes in cinematic view
- [ ] Invader taglines and descriptions (46 of 47 are blank)
- [ ] About 150 leftover helper files from deleted monsters
- [ ] Old `Source/` folder at the project root: not used by the game. It holds early wave and core-health code worth reading first.
- [ ] Design docs that are out of date: Map, New Game, Store, store_items, Random Events (needs Andy's permission)

## Decisions that block work

1. Difficulty names: the game uses Sanctuary / Standard / Iron Ley; `Design/Difficulty.md` says Easy / Normal / Hard. Same setting?
2. Can Difficulty change raid timing, mana income or prices, or only raid size?
3. Mana and essence: one resource or two?
4. How is a run won, or is it endless?
5. Do golems and sentinels respawn, or are they bought once each?

## Already done, but still open in older lists

- Dungeon inventory (I), settings menu, cinematic view (L), gallery inspect sheet
- Hero spawns, wired for all six families through the Randomness setting
- Narbash's drum hidden
- Map cell size changed to 300

## Suggested order

1. Core health, basic combat and one simple invader walking in through an entrance
2. Raid timer with Resonance Plate, Drag Lattice and Loot Bait working. **This is the first real playable loop.**
3. XP, core levels and absorbing the dead
4. Remaining traps and powered rooms
5. Random event effects
6. Tutorial, Will and start screen
7. Deeper levels, smarter AI, sound and polish

## Parked, not counted above

Trailer, new monster families, core color powers, and the trap ideas in `todo/ideas.md`.
