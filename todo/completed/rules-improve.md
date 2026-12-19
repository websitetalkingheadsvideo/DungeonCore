# Rules to improve

Working list from the 19 Dec 2026 skills/rules review. Do these in order. Skills are a later list.

## Done

- [x] `.cursor/commands/next.md` — stripped Pair / deploy / missing-file leftovers. `/next` stays.
- [x] `.cursor/rules/gallery-is-canon.mdc` — all four galleries are canon, each for its own roster.
- [x] Merge link rules into `.cursor/rules/markdown-local-links.mdc`.
- [x] Delete leftover `.cursor/rules/deliverable-links.mdc`.
- [x] 2. `.cursor/rules/content-folder-layout.mdc` — added `Denizen` and `Materials`. `CC_Rigs` lives under `CharacterCreator`. `MSPresets` lives under `Materials`. Pack leftovers removed from Content root.
- [x] 3. `.cursor/rules/asset-library-first.mdc` — wire step is Blueprint / level / MCP. Dead `AssignLibraryMesh` / `AssignLibraryMaterial` helpers are gone.
- [x] 4. `.cursor/rules/design-docs.mdc` — topic table covers every `Design/*.md` plus `Map/` and `Random Events/`. Drive-letter link is repo-relative. Pillars match current Theme / General / fonts (core wears chosen theme; 16:9).
- [x] 5. Merged `design-docs-write-permission.mdc` and `monsters-tier-grid.mdc` into `design-docs.mdc`. Both leftover files deleted. `gallery-is-canon.mdc` now points at `design-docs.mdc`.
- [x] 6. `.cursor/rules/next-no-untracked.mdc` — hard rule kept. `alwaysApply: false`. `next.md` requires reading the rule on `/next`.
- [x] 7. `.cursor/rules/reference-images-versioning.mdc` — `alwaysApply: false`, globs kept. Design write-lock: do not retarget `Design/*.md` without permission.
- [x] 8. `.cursor/rules/dry-reuse-before-new.mdc` — reuse check kept. `alwaysApply: false`, globs `**/*.h,**/*.hpp,**/*.cpp`. Does not apply to gallery / texture / mesh turns.

## Next

Rules list 1–8 is done. Skills are a later list.

## Leave alone unless something breaks

- [ ] `.cursor/rules/pie-close-freely.mdc`
- [ ] `.cursor/rules/mcp-down-stop.mdc`
- [ ] `.cursor/rules/long-running-process-cap.mdc`
- [ ] `.cursorrules`
