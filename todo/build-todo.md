# Dungeon Core: what is left to build

Scanned 25 Dec 2026 from the design docs, the plans in `todo/`, `TODO.md`, the C++ and the live Blueprints.
Where a doc and the build disagreed, the build won. Nothing here was play-tested during the scan.

**Tags:** `[NEW]` nothing exists yet. `[PART]` some of it exists. `[DECIDE]` needs a choice from Andy first.

## The short version

You can dig, find hidden places, place items, buy monsters, save and load. Nothing can attack the dungeon yet,
so nothing can be won or lost. Combat, invaders and core health come first because most other systems wait on them.

---

## 1. The fight (build first)

- [ ] `[NEW]` **Core health and game over.** The core has no health. Add damage, a health bar, a lose screen and restart.
- [ ] `[PART]` **Combat.** Health, damage, attack, death. The numbers are drafted for 30 defenders and 47 invaders in
      `Data/character-sheets.json`, and the C++ sheet parts exist, but the dungeon does not use them.
- [ ] `[NEW]` **Combat animations.** Hook up attack, hit and death for monsters and invaders. Only idle and walk play in the game today.
- [ ] `[NEW]` **Invaders in the dungeon.** Spawn at an open entrance, walk to the core, attack, retreat. `IsBreachOpen` is ready for this.
- [ ] `[NEW]` **Raids.** Timer, warning, start and end. First raid is always Common, never Paragon.
- [ ] `[NEW]` **Raid sizes** by core level and Difficulty (design: `Design/Difficulty.md`).
- [ ] `[NEW]` **Raid lock.** No digging, store or worker jobs while invaders are inside.
- [ ] `[NEW]` **Basic defender AI.** Notice, chase, guard, give up.

## 2. Economy and growth

- [ ] `[NEW]` **Core levels 1-10 and XP.** Unlocks deeper levels, raid scaling, bosses and mana income.
- [ ] `[NEW]` **Absorb the dead** for mana or essence, and to unlock new monsters and traps.
- [ ] `[NEW]` **Powered rooms.** Rooms on or off, with glowing ley lines. The Ley Conduit and Spore Generator need this.
- [ ] `[NEW]` **Reputation.** Too deadly brings armies, too easy starves the core.
- [ ] `[NEW]` **Store unlocks.** Every item is open from the start.
- [ ] `[NEW]` **Sell, move or remove placed items.** Removal works only from the debug console.
- [ ] `[PART]` **Worker XP.** The jobs exist; the XP does not.
- [ ] `[DECIDE]` Is essence separate from mana? The docs use both; the game only has mana.

## 3. Store items

**Working (5 of 18):** Monster Generator, Mana Generator, Map Table, Entrance, Mana Reservoir (adds 25 to the mana limit).

### In the store, but do nothing yet

- [ ] Resonance Plate Trap (the tutorial's first trap)
- [ ] Prism Beam Trap, then Mirror Pillar, which bends its beam
- [ ] Gravity Well Trap
- [ ] Drag Lattice (slows invaders)
- [ ] Spore Generator (sleep)
- [ ] Loot Bait
- [ ] Ley Conduit
- [ ] Siphon Font
- [ ] Unshackled Golem: model is imported, but the store still places a plain block
- [ ] Shard Sentinel: same
- [ ] Runaway Cart Trap: also needs rails, and still places a plain block
- [ ] Stair: places, but leads nowhere until deeper levels exist
- [ ] Mana Reservoir: spill its mana when broken

### Model made, not in the store yet

- [ ] Mimic
- [ ] Crystal Barricade
- [ ] Alarm Chime
- [ ] Mending Node
- [ ] Scrying Lens
- [ ] Displacement Glyph (enter and exit pair)
- [ ] Mirage Veil
- [ ] Decoy Core

### Store polish

- [ ] Show the real model while dragging, not a plain block
- [ ] Trap reset by workers between raids
- [ ] Mimic icon: add the tooth seam so the player can tell it from Loot Bait

## 4. Map and hidden places

- [ ] `[PART]` **Deeper levels** at core levels 4, 7 and 10. The generator is written, but there is no way to view or dig them.
- [ ] `[PART]` **Dark Cathedral:** ghosts wake and workers cleanse it (built 25 Dec, waiting for Andy to see it); the choir and consecrated ground do not exist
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

- [ ] `[PART]` **Event effects.** The timer, dice roll and announcement work, but no event does anything. Only 3 placeholder events are loaded.
- [ ] `[NEW]` **Load the real pool:** 36 general events and 22 place events are designed.
- [ ] `[NEW]` **Dungeon Tier 0-4,** so young dungeons get gentler events
- [ ] `[NEW]` **Choice window** for events that ask the player something
- [ ] `[NEW]` **Clickable map marker** and a key to snap the camera back
- [ ] `[NEW]` **Turn events off** during the tutorial and raids. The switches exist; nothing flips them.
- [ ] `[NEW]` **Event visuals:** gas, flood, ice, spores and others
- [ ] `[NEW]` **Denizens in play.** Most models are done. Only Gollum has behavior.

## 6. Smarter behavior (after basic combat)

- [ ] Invader parties: stick together, learn from traps, get greedy for loot
- [ ] Defenders: spot hidden invaders, take cover, flank
- [ ] Special powers for every monster and invader
- [ ] Workers: job queue, safe rooms, fleeing, being killed by invaders
- [ ] Difficulty: saved with the game, but nothing in the dungeon changes with it yet
- [ ] Fey: let the player choose which fairy appears

## 7. Start, tutorial and Will

- [ ] `[NEW]` **Start screen** (Continue, New, Load, Options). The game opens straight on New Game.
- [ ] `[NEW]` **New Game transition:** core flare, wall shatter, camera flying in
- [ ] `[NEW]` **Tutorial:** 13 steps, with skip
- [ ] `[PART]` **Will.** His text box works for store refusals. Still to do: his wisp effect, intro, FAQ, hints and message log.
- [ ] `[NEW]` **Core color picker**
- [ ] New Game card art for Difficulty and Map Size

## 8. Sound, screens and release

- [ ] `[PART]` **Sound.** I found one alert sound. Still to do: music, digging, traps, combat, monsters, menus.
- [ ] `[PART]` **Settings:** key remapping and separate music and effects volume
- [ ] `[NEW]` **Inspect sheet in the dungeon.** It works in the gallery only.
- [ ] `[NEW]` **In-game debug console window.** The commands work already.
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
