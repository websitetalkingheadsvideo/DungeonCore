# Denizen characters — build list

> Design source of truth: [Design/Denizens.md](../Design/Denizens.md). Art detail per character: [Design/Random Events/asset-needs.md](../Design/Random%20Events/asset-needs.md). Events that use them: [Design/Random Events.md](../Design/Random%20Events.md).

**Goal:** Produce the fifteen Denizen characters the Random Events pool calls
for — six genuinely new, two as Niagara effects, seven as reuse or already on
another backlog.

**Architecture:** Denizens are a third `EntityKind` beside Defender and Invader.
No `FamilyId`, no `Tier`, no generator spawns them, none goes in
`L_MonsterTierGallery`. Content lives in `/Game/Denizens/<Role>/<Name>`.

**Tech stack:** Hi3D → Blender → Character Creator → AccuRIG → UE 5.8, per
[Design/Random Events/asset-needs.md](../Design/Random%20Events/asset-needs.md)
and the project's import recipe. Humans with visible faces take the 3D Wrap head
step.

**Global constraints:**

- **One skeleton per character, always.** Never point an import at a shared
  skeleton; share animation through `IK_*` / `RTG_*` retargeting only.
- Reference families by **name**, never by `ECharacterFamilyId` index. Never
  `Goblins` — no spawn art.
- Reusing an invader mesh does **not** make a character an Invader.
- Re-export under the character's own name to `D:\DungeonCore`, and save the CC
  project under the same name.
- No `.uasset` / `.umap` edits by agent tooling that bypasses project workflow.

---

## Phase 0 — category exists

- [ ] C++: third `EntityKind` value `Denizen`
- [ ] C++: `DenizenRole` enum — `Dweller` | `Squatter` | `Drifter` | `Beast`
- [ ] C++: make `ArchetypeId` **optional** (it is Required for both current kinds)
- [ ] C++: cap denizen `Abilities[]` at **0–1 active**; leave the invader two-actives rule alone
- [ ] C++: `OwnerLocation`, `bUnique`, `bHostileOnSight`, `bAbsorbable`, `bTamable` authored fields; `bAllied` runtime
- [ ] Create `/Game/Denizens/` with `Dweller/`, `Squatter/`, `Drifter/`, `Beast/`
- [ ] Sheet rows for all fifteen in the shared schema ([Character-Sheets.md](../Design/Character-Sheets.md))

## Phase 1 — reuse, no art needed

Seven characters that need a sheet row and nothing else.

- [ ] **Lost traveler** — Drifter. Point at an existing invader mesh
- [ ] **Deserter** — Drifter. Existing invader mesh; `bAbsorbable`
- [ ] **Dwarven prospectors** — Drifter. `Invaders/Dwarf/Dwarf_Fighter`
- [ ] **Dwarven surveyor** — Drifter. Same mesh, non-hostile, `bHostileOnSight = false`
- [ ] **Smugglers ×3** — Drifter. Distinct CC variants (lookout / hauler / fence); **not** Eva/thief mesh reuse. UE5 + TempMotion each; gallery like prospectors.
- [ ] **Stray creature** — Beast. Any family minion mesh; `bAbsorbable`
- [ ] **Deep horror** — Dweller. Stand in `Mutant_Boss`; revisit only if the silhouette disappoints
- [ ] Smoke test: a Denizen sheet row with no `ArchetypeId` loads and spawns

## Phase 2 — the two Niagara ones

Not skeletal characters. Cheapest real content on the list.

- [ ] **Bat flock** — Beast. Niagara; must read at dungeon-camera distance
- [ ] Bat behaviour: lifts fog radius 2 around entrances while alive
- [ ] **Rat swarm** — Beast. Niagara; small, reads as chewing at a generator
- [ ] Decide whether either needs a kill volume or is purely cosmetic state

## Phase 3 — Gollum

One character, five events, the highest value per unit of work.

- [ ] Concept pass — he must read as a sneak at dungeon-camera distance, not a monster tier
- [ ] Hi3D → CC → AccuRIG; **own skeleton**
- [ ] Sheet row: Dweller, `bUnique`, `OwnerLocation = UnderGroundLake`
- [ ] Anims: idle, sneak, grab/kill, flee. Retarget via `IK_` / `RTG_` pair
- [ ] Confirm no `L_MonsterTierGallery` slot is wanted for him
- [ ] PIE: reveal the lake, leave one worker alone, confirm the hunt fires and he vanishes

## Phase 4 — the bandits

Three characters, the biggest single job here.

- [x] Decide the shared look first — one camp, so they read as one group
- [x] **Bandit fighter A** — Squatter. Human, 3D Wrap head — `/Game/Denizen/Bandits/Bandit1`
- [x] **Bandit fighter B** — variant. Different kit, same colour family — `/Game/Denizen/Bandits/Bandit2`
- [x] **Bandit scout** — Squatter. Lighter kit; must read as a sneak at a glance — `/Game/Denizen/Bandits/Bandit_Scout`
- [ ] Anims: idle, sleep (for Drunken night), patrol, melee
- [ ] Sheet rows: `OwnerLocation = BanditCamp`, `bHostileOnSight = true`
- [x] Confirm 3D Wrap is the route before starting three of them

**Gallery:** `L_DenizenGallery` (or equivalent) **not started** — meshes are in UE; no denizen review map yet.

## Phase 5 — hatchling

- [ ] Decide the colour family question: Mutants juvenile, or its own look
- [ ] Hi3D → CC → AccuRIG; own skeleton; small and fast
- [ ] Anims: hatch/emerge, idle, scurry, attack
- [ ] Sheet row: Dweller, `OwnerLocation = InfestedCave`, `bHostileOnSight = true`, `bAbsorbable`
- [ ] PIE: hatch with a worker in the room, with a minion in the room, and with the room empty

## Phase 6 — ghost

Cheapest of the new characters; most of it is material work.

- [ ] Mesh + translucent material; no ground contact
- [ ] Anims: drift, haunt. No walk cycle needed
- [ ] Sheet row: Dweller, `OwnerLocation = DarkCathedral`
- [ ] Haunt effect: monsters in the affected room stop working or fighting

## Phase 7 — starving beast

The only tamable one, so it needs two behaviour states.

- [ ] Large quadruped. Hi3D → CC → AccuRIG; own skeleton
- [ ] Anims: hungry idle, hostile charge, **tamed guard idle**
- [ ] Sheet row: Beast, `bTamable = true`; `bAllied` set at runtime on taming
- [ ] Confirm a tamed beast is **not** promoted to Defender — no family, no tier, cannot respawn
- [ ] PIE: feed it, confirm it guards; refuse it, confirm it comes in hostile

---

## Suggested first vertical slice

**Phases 0 → 1 → 3.** The category, the seven free reuse rows, and Gollum.
That proves the third `EntityKind` end to end and lights up five location events
for one character's worth of art.

## Non-goals

- Giving denizens families, tiers or generator spawns
- Promoting a tamed denizen into a Defender
- Building any location art — that is tracked in [map-plan.md](./map-plan.md)

## Deferred — Denizen gallery

- [ ] Separate review map (not `L_MonsterTierGallery`) when denizen roster needs a lineup — **not started** (bandits are in UE without a gallery placement)
