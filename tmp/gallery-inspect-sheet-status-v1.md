# Gallery inspect sheet (I) — complete

- Clean DungeonCoreEditor build: **succeeded**.
- UCharacterSheetSubsystem and UDungeonCharacterSheetInspectWidget: registered in live module.
- BP_GalleryPawn: IDown edge detection → KeyInspect → ToggleGalleryInspectSheet.
- Selected exhibit label Family_Tier resolves to JSON Family.Tier.
- Panel: SheetId / Archetype, DisplayName, Tagline, ShortDescription, Vitals, Ratings, Abilities, Knowledges (hidden when empty).
- Blueprint compiled and saved via Unreal MCP.
- PIE smoke test: gallery map starts cleanly; no-selection path is a no-op.

Manual visual acceptance: click an exhibit in PIE, press **I**, confirm the panel sits beside the mesh; press **I** again to close.
