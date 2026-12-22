# Dungeon Core — TODO

## Cinematic / interior view — object scale review

- [ ] Review every object that appears in the Cinematic (interior) view and determine whether each one should be **smaller**.

  Context for the review: the roam camera now sits at an eye height of **136 cm** (the pawn stands at Z 96, the `POV` camera is `RelativeLocation Z = 40`). Anything that reads as oversized at that eye height needs adjusting.

  Objects to check in that view:
  - Dungeon core (the large ovoid on the plinth)
  - Mana Generator
  - Monster Generator
  - Spore Generator
  - Placed store props (crystals, barrels, lamps, etc.)
  - Monsters / creatures
  - Wall lamps and their light radius
  - Room crystals and the plinth

  For each object, record the verdict (keep / shrink) and the new scale here.
