// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DungeonMapTypes.generated.h"

/** The places a run can hide in the rock. Concepts: Design/Map/locations.md. */
UENUM(BlueprintType)
enum class EDungeonLocationType : uint8
{
	UndergroundLake UMETA(DisplayName = "Underground Lake"),

	/** The lake with an island in the middle, and something living on it. */
	UndergroundLakeIsland UMETA(DisplayName = "Underground Lake (island)"),

	VeinOfOre UMETA(DisplayName = "Vein of Ore"),

	DarkCathedral UMETA(DisplayName = "Dark Cathedral"),

	BanditCamp UMETA(DisplayName = "Bandit Camp"),

	InfestedCave UMETA(DisplayName = "Infested Cave"),

	/** The only one on the mountain's edge: a way in from outside once it is found. */
	WaterfallEntrance UMETA(DisplayName = "Waterfall Entrance"),

	/** Its rats go out and chew generators. Saves store the number, so new places go at the end. */
	RatNest UMETA(DisplayName = "Rat Nest")
};

/** A generator the rats have stopped, until a worker mends it. */
USTRUCT(BlueprintType)
struct FDungeonChewedItem
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 Cell = INDEX_NONE;

	/** What stood there, as in BP_DungeonGrid.Placed. */
	UPROPERTY(BlueprintReadWrite)
	int32 Item = 0;

	/** Seconds of mending done. Kept when the worker leaves. */
	UPROPERTY(BlueprintReadWrite)
	float Repaired = 0.0f;

	/** A worker is mending it right now. Worked out each tick. */
	UPROPERTY(BlueprintReadWrite)
	bool bWorked = false;
};

/**
 * One place, hidden or found.
 *
 * Its squares stay ordinary rock in BP_DungeonGrid.Cells until it is found, because every reader of
 * Cells treats any non-zero value as open floor. This list is the only record that they are special.
 */
USTRUCT(BlueprintType)
struct FDungeonLocation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	EDungeonLocationType Type = EDungeonLocationType::UndergroundLake;

	/** What the player is told when it is found. */
	UPROPERTY(BlueprintReadWrite)
	FString Name;

	/** Lowest square of the footprint on each axis. */
	UPROPERTY(BlueprintReadWrite)
	int32 X = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 Y = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 SizeX = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 SizeY = 0;

	UPROPERTY(BlueprintReadWrite)
	bool bRevealed = false;

	/** Dealt with for good. Its dressing goes and it becomes an ordinary room. */
	UPROPERTY(BlueprintReadWrite)
	bool bCleared = false;

	/** Worker-seconds already put into clearing it. Kept when the workers leave. */
	UPROPERTY(BlueprintReadWrite)
	float WorkDone = 0.0f;

	/** Infested cave: seconds workers have spent in it with no guard since the last egg hatched. */
	UPROPERTY(BlueprintReadWrite)
	float HatchTime = 0.0f;

	/** Infested cave: a minion or stronger is standing in it right now. Worked out each tick. */
	UPROPERTY(BlueprintReadWrite)
	bool bGuarded = false;

	/** Dark cathedral: seconds since it was found. Its ghosts are awake once this reaches HauntSeconds. */
	UPROPERTY(BlueprintReadWrite)
	float HauntTime = 0.0f;

	/** Rat nest: seconds until the rats next go out. The first wait is shorter than the rest between raids. */
	UPROPERTY(BlueprintReadWrite)
	float RatRest = 60.0f;

	/** Rat nest: every generator its rats have stopped that is not mended yet. Stays after the nest is cleared. */
	UPROPERTY(BlueprintReadWrite)
	TArray<FDungeonChewedItem> Chewed;
};
