# Location events

Events that belong to a **revealed location** rather than to the dungeon at
large. Added 3 Dec 2026.

The two existing systems are: [Random Events](../Random%20Events.md) — timed
boons/banes/choices from a global pool — and
[locations](../Map/locations.md) — world content stamped at Start Game and revealed
by dig. Locations were one-shot: reveal it, work it, done.

**Location events make a revealed location keep acting.** A bandit camp whose
owners come home, a clutch of eggs that hatches, Gollum hunting in your
tunnels. That turns *revealing* a location into a risk decision instead of a
free reward, and it gives the back half of a run content that the global pool
can't supply, because it is specific to what the player actually dug into.

## How it differs from a global event

| | Global event | Location event |
| --- | --- | --- |
| Eligible when | Timer elapses, gates pass | Owner location is **revealed** and in the required **state** |
| Scope | Whole dungeon | That location + its neighbourhood |
| Picked by | Weighted roll over the pool | Weighted roll over that location's own table |
| Can repeat | Per catalog | Per-location cooldown; some once per location |

## Trigger types

| Type | Fires when | Example |
| --- | --- | --- |
| `OnReveal` | The dig front first contacts the footprint | Gollum notices the dungeon |
| `Timed` | Scheduler picks it, like a global event | Bandits return to camp |
| `Reactive` | A world condition is met — no timer | A worker is alone within N tiles of the lake |
| `Decay` | The location has sat unresolved for T minutes | The lake floods back and undoes clearing |

`Reactive` events bypass the scheduler and the one-at-a-time gate, because
they're the player's own doing. They still respect **no core defense** and the
post-event cooldown.

## Target and camera

Location events are the **fixed-target** class in
[Where it happens](../Random%20Events.md#where-it-happens--target-and-camera):
`TargetQuery: Owner` resolves to the owner location's footprint, so there is
never an empty resolve and the camera always has somewhere to point.

Two cases where the target is *not* the footprint:

| Event shape | Target |
| --- | --- |
| The location sends something out | Where the thing **is now** — Gollum's victim, the bandit scout's tunnel, the prospectors' new cut |
| The location affects its surroundings | The affected room, not the location — ghosts haunting next door, biomass creep's newest tile |

Camera follows the same table as the global pool: reactive kills get a ping
after the fact, fused warnings auto-pan, choices frame the spot.

## Rules

- **Revealed only.** A location in fog never fires events. Dig at your own pace.
- **Pressure builds.** A revealed location left unresolved gains weight over
  time, so ignoring a bandit camp is a choice with a cost.
- **One per location at a time**, on its own cooldown, separate from the
  global cooldown.
- **Never fatal**, same as the global pool — a location event can cost workers,
  rooms or resources, not the core.
- **Resolving the location closes its table.** Clear the camp, kill Gollum,
  absorb the clutch, and those events stop rolling.

## LocationEventDef (sketch)

Extends `EventDef` in [Random Events.md](../Random%20Events.md):

```
LocationEventDef : EventDef
  OwnerLocation: UnderGroundLake | BanditCamp | InfestedCave | DarkCathedral | VeinOfOre | WaterfallEntrance
  RequiresState: Revealed | Occupied | BeingWorked | Cleared | Abandoned
  Trigger: OnReveal | Timed | Reactive | Decay
  ReactiveCondition: LoneUnitWithin:N | RoomOccupied | WorkStalled:T | …
  Cooldown, bOncePerLocation
  UnresolvedWeightRamp: weight gain per minute revealed
```

---

## Bandit Camp *(new location — see [locations.md](../Map/locations.md))*

Rows for every event below are in **[events-locations.json](./events-locations.json)**
— its own table, deliberately not part of `DT_RandomEvents`. **Blocked on there
being a location system at all:** the table, its row struct and the per-location
draw all need C++ first. Per-location cooldown moved to code with the rest of the
gate order.

Pack: **Medieval Fantasy Cave Camp**
([asset candidates](./location-asset-candidates.md), Tier A).

| Event | Trigger | What happens |
| --- | --- | --- |
| **Bandits return** | `Timed`, state `Abandoned` | The camp's owners come home and attack whatever is standing in the room. Left alone, they fortify, and from then on they raid your tunnels for mana on their own schedule. |
| **Bandit scout** | `Timed`, state `Occupied` | One bandit wanders the dungeon mapping it. Kill him before he reaches an exit or the next raid arrives with your layout ([Invaders.md](../Invaders.md)). |
| **Drunken night** | `Timed`, state `Occupied` | The camp is asleep around the fire. A short window to take it with no fight. |
| **Smoke signal** | `Timed`, state `Occupied` | The campfire smoke is seen outside; an invader patrol heads for the nearest entrance. |

## Infested Cave *(new location — see [locations.md](../Map/locations.md))*

Pack: **Alien Cave Biome** (Tier A). Natural home turf for the Flesh Mutant
family ([Monsters.md](../Monsters.md)).

| Event | Trigger | What happens |
| --- | --- | --- |
| **Egg hatches** | `Timed`, state `Occupied` | One egg splits and the thing inside attacks whatever shares the room — a worker, a minion, or nothing at all if the room is empty. |
| **The clutch stirs** | `Timed` → `FusedWarning` | Will warns that three eggs will hatch shortly. Wall the room off, or put monsters in it and let them earn their keep. |
| **Take an egg** | `ChoiceSlate` | Absorb one for a new pattern, or leave the clutch intact as a free hazard — invaders who path through the cave get swarmed instead of reaching the core. |
| **Biomass creep** | `Decay`, state `Occupied` | The organic growth spreads one tile into your tunnels per interval until the cave is cleared. Spread tiles can't hold store items. |

## Underground Lake / Gollum's island

Existing location. Gollum is currently only an `OnReveal` note; this is his
whole table.

| Event | Trigger | What happens |
| --- | --- | --- |
| **Gollum notices** | `OnReveal` | He slips off the island into the dungeon. Will pings it once. |
| **Gollum hunts** | `Reactive` — lone unit within N tiles | He kills the lone worker or minion and vanishes. The counter is positioning: never leave one alone near the water. |
| **Gollum steals** | `Timed` | He takes a placed store item or a stack of resource instead of a life. Corner him and you get it back. |
| **Something in the water** | `Timed`, state `BeingWorked` | Lake clearing stalls until a creature in the shallows is killed. |
| **The lake rises** | `Decay`, work abandoned | Water comes back and undoes clearing progress. |

## Dark Cathedral

| Event | Trigger | What happens |
| --- | --- | --- |
| **Ghosts wake** | `OnReveal` or `Timed` | Ghosts drift into a neighbouring room; monsters there won't work or fight until it's cleansed. |
| **The choir** | `Timed` | The cathedral sings. For one raid, invaders in the dungeon are drawn to it instead of to the core — a free decoy. |
| **Consecrated ground** | `Timed`, state `Occupied` | Undead-family monsters within N tiles are weakened until the cathedral is claimed. |

## Vein of Ore

| Event | Trigger | What happens |
| --- | --- | --- |
| **The vein collapses** | `Timed`, state `BeingWorked` | Work stops and the face must be re-dug. |
| **Deep strike** | `Timed`, state `BeingWorked` | Workers break into a far bigger seam: worker cap +2 again and yield doubles. |
| **Prospectors** | `Timed` | Dwarves outside have followed the same seam and start cutting their own tunnel toward it. They arrive dug-in, not at an entrance. |

## Waterfall entrance

| Event | Trigger | What happens |
| --- | --- | --- |
| **Flash flood** | `Timed` | The falls surge; water pushes a short way into the nearest tunnels and briefly cuts those tiles off. |
| **Smugglers** | `Timed` | Someone is using the hidden way as a stash drop. Free loot in the cave — and they come back for it. |
| **Frozen over** | `Timed` | The falls ice up; nothing can path through this entrance for a while. |

---

## Open questions

- Do location events share the global frequency budget, or run on their own
  timer per location? **Lean:** own timer, so a big map isn't quieter.
- `UnresolvedWeightRamp` cap — pressure should build, not become constant.
- Is Gollum unique (one per run, named) or a `Hazard` archetype that other
  locations can also carry? **Lean:** named and unique.
- Can bandits and an infested cave interact — bandits walk into the clutch?
  Fun, but out of v1.
- Reactive events and fog: does **Gollum hunts** need the room to be in sight,
  or can the player just get a Will ping after the fact? **Lean:** ping after.
