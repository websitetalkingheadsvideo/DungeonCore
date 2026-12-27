// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Map/DungeonMapTypes.h"
#include "Run/DungeonRunSettings.h"

/** One catalog row. Sizes are in squares; an entrance runs inward from the edge by SizeInward. */
struct FDungeonLocationDefinition
{
	EDungeonLocationType Type;

	const TCHAR* Name;

	int32 SizeAlong;

	int32 SizeInward;

	bool bEntrance;
};

/** Every tunable number behind the hidden places, in one spot. */
namespace DungeonMapSettings
{
	/** Vein of Ore and Dark Cathedral sizes are placeholders: locations.md does not give them. */
	constexpr FDungeonLocationDefinition Catalog[] = {
		{ EDungeonLocationType::WaterfallEntrance, TEXT("Waterfall Entrance"), 1, 2, true },
		{ EDungeonLocationType::UndergroundLake, TEXT("Underground Lake"), 3, 3, false },
		{ EDungeonLocationType::UndergroundLakeIsland, TEXT("Underground Lake"), 3, 3, false },
		{ EDungeonLocationType::VeinOfOre, TEXT("Vein of Ore"), 2, 2, false },
		{ EDungeonLocationType::DarkCathedral, TEXT("Dark Cathedral"), 3, 5, false },
		{ EDungeonLocationType::BanditCamp, TEXT("Bandit Camp"), 3, 3, false },
		{ EDungeonLocationType::InfestedCave, TEXT("Infested Cave"), 3, 3, false },
		{ EDungeonLocationType::RatNest, TEXT("Rat Nest"), 3, 3, false }
	};

	/** Squares of plain rock kept around every place, so no two open into each other. */
	constexpr int32 Padding = 1;

	/** Nearest a place may come to the core square, in squares on the longer axis. */
	constexpr int32 MinInteriorDistance = 5;

	constexpr int32 MinEntranceDistance = 8;

	/** Workers that count toward clearing a lake at once; any more just stand there. */
	constexpr int32 MaxLakeWorkers = 2;

	/** Total work in a lake, in worker-seconds: 20 minutes for one worker, 10 for two. */
	constexpr float LakeWorkSeconds = 20.0f * 60.0f;

	/** An infested cave takes the same work as a lake. An egg hatches after this long with workers in it and no guard. */
	constexpr float HatchSeconds = 120.0f;

	/** Ghosts wake this long after a dark cathedral is found. Cleansing it takes the same work as a lake. */
	constexpr float HauntSeconds = 120.0f;

	/** What rats go for, as BP_DungeonGrid.Placed holds them (the store's item number plus one). */
	constexpr int32 MonsterGeneratorItem = 1;
	constexpr int32 ManaGeneratorItem = 2;

	constexpr bool IsGenerator(const int32 PlacedItem)
	{
		return PlacedItem == MonsterGeneratorItem || PlacedItem == ManaGeneratorItem;
	}

	/** Rest between raids, and how soon the rats look again when there was nothing to go for. The first wait is FDungeonLocation::RatRest. */
	constexpr float RatRestSeconds = 180.0f;
	constexpr float RatRetrySeconds = 10.0f;

	/** Gnawing time before a generator stops. */
	constexpr float RatChewSeconds = 10.0f;

	/** A minion or stronger this near a generator, in squares, keeps the rats off it. */
	constexpr int32 RatGuardSquares = 2;

	/** How long one worker beside a chewed generator takes to mend it. */
	constexpr float RepairSeconds = 30.0f;

	/** Looting the bandit camp is a quick job for one worker. */
	constexpr int32 MaxCampWorkers = 1;
	constexpr float CampWorkSeconds = 60.0f;

	/** Workers that can mine a vein at once, and the mana each brings in per second. A vein never runs dry. */
	constexpr int32 MaxVeinWorkers = 2;
	constexpr float VeinManaPerWorker = 1.0f;

	/** How far each found vein raises the worker limit. */
	constexpr int32 VeinWorkerLimitBonus = 2;

	/** A hidden place shows a hint in the fog once clear ground is this near, in squares, growing from faint to full. */
	constexpr int32 HintRange = 8;
	constexpr float FaintestHint = 0.3f;

	/** Places per run, entrances included. */
	constexpr int32 GetLocationCount(const EDungeonMapSize Size)
	{
		return Size == EDungeonMapSize::Small ? 3 : (Size == EDungeonMapSize::Large ? 8 : 5);
	}

	/** Pinned to the low end of the design's 1 / 1-2 / 2-3 for the first version. */
	constexpr int32 GetEntranceCount(const EDungeonMapSize Size)
	{
		return Size == EDungeonMapSize::Large ? 2 : 1;
	}
}
