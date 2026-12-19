# Rules to improve

Working list from the 19 Dec 2026 skills/rules review. Do these in order. Skills are a later list.

## Done

- [x] `.cursor/commands/next.md` — stripped Pair / deploy / missing-file leftovers. `/next` stays.
- [x] `.cursor/rules/gallery-is-canon.mdc` — all four galleries are canon, each for its own roster.
- [x] Merge link rules into `.cursor/rules/markdown-local-links.mdc`.
- [x] Delete leftover `.cursor/rules/deliverable-links.mdc`.

## Next

- [ ] 2. `.cursor/rules/content-folder-layout.mdc` — allowlist is behind disk. Add `Denizen` (skills already import `/Game/Denizen/`). Decide `CC_Rigs` and other live top-level folders (`Materials`, `Generated_Materials`, `MSPresets`, `Scene_OldMine`, `Medieval_Assassin_Girl`).
- [ ] 3. `.cursor/rules/asset-library-first.mdc` — stop wiring through dead `AssignLibraryMesh` / `AssignLibraryMaterial` in `DungeonChunkActor.cpp`. Match how assets are actually placed now (Blueprint / MCP).
- [ ] 4. `.cursor/rules/design-docs.mdc` — expand the topic table (Store, Denizens, Map, Random Events, Theme, Character-Sheets, …). Replace the `e:\Dungeon Core\...` link with a repo-relative path.
- [ ] 5. Merge `.cursor/rules/design-docs-write-permission.mdc` and `.cursor/rules/monsters-tier-grid.mdc` into `design-docs.mdc`. `monsters-tier-grid` only loads when `Design/Monsters.md` is open.
- [ ] 6. `.cursor/rules/next-no-untracked.mdc` — keep the hard rule; drop `alwaysApply`. It only matters on `/next`. Point `next.md` at it (already does).
- [ ] 7. `.cursor/rules/reference-images-versioning.mdc` — drop the `alwaysApply` + globs combo. Add the Design write-lock: do not retarget `Design/*.md` without permission.
- [ ] 8. `.cursor/rules/dry-reuse-before-new.mdc` — keep the reuse check; scope it to C++ / Blueprint edits so it does not fire on gallery and texture turns.

## Leave alone unless something breaks

- [ ] `.cursor/rules/pie-close-freely.mdc`
- [ ] `.cursor/rules/mcp-down-stop.mdc`
- [ ] `.cursor/rules/long-running-process-cap.mdc`
- [ ] `.cursorrules`
