// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Map/DungeonMapTypes.h"
#include "Run/DungeonRunSettings.h"
#include "DungeonMapLibrary.generated.h"

/**
 * Decides where a run's hidden places are, and when a dig has found one.
 *
 * Pure rules with no state: BP_DungeonGrid owns the list, the cells and everything the player sees.
 */
UCLASS()
class DUNGEONCORE_API UDungeonMapLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * The places hidden in the top level of the mountain. The same seed, size and mountain always
	 * give the same list. Mountain is BP_DungeonGrid.Mountain, one entry per square of a
	 * GridSide x GridSide grid with the core in the middle square.
	 *
	 * Logs an Error and returns fewer when the mountain has no room for them all.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Map")
	static TArray<FDungeonLocation> GenerateLocations(int32 RunSeed, EDungeonMapSize MapSize, int32 GridSide, const TArray<bool>& Mountain);

	/**
	 * Opens every hidden place that open floor now touches: marks it found and turns its squares to
	 * dug floor (1). Returns the places found by this call, which is usually none.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Map")
	static TArray<FDungeonLocation> OpenTouchedLocations(UPARAM(ref) TArray<FDungeonLocation>& Locations, UPARAM(ref) TArray<int32>& Cells, int32 GridSide);

	/** Squares of a place's footprint, as Y * GridSide + X. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static TArray<int32> GetLocationCells(const FDungeonLocation& Location, int32 GridSide);

	/** True while a place must still be cleared before anything can be built in it. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static bool NeedsClearing(const FDungeonLocation& Location);

	/** True when workers can clear this place by working in it: the lakes, the infested cave, the rat nest, the cathedral by cleansing it, and the camp by looting it. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static bool CanWorkersClear(const FDungeonLocation& Location);

	/** Workers that count at once in this place; any more just stand there. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static int32 GetMaxWorkers(const FDungeonLocation& Location);

	/** True when the rats have stopped the generator on this square and nobody has mended it yet. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static bool IsChewed(const TArray<FDungeonLocation>& Locations, int32 Cell);

	/** True when Cell is inside a found place that workers can clear or mine, or beside a chewed generator, so a worker there has a job. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static bool IsWorkCell(const TArray<FDungeonLocation>& Locations, int32 Cell, int32 GridSide);

	/** What to show over a place that takes workers: who it still needs, or how the work is going. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static FString GetClearingText(const FDungeonLocation& Location, const TArray<int32>& WorkerCells, int32 GridSide);

	/**
	 * Puts Seconds of work into every place that has workers standing in it. WorkerCells is one
	 * entry per worker that has stopped walking. Returns the places finished by this call.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Map")
	static TArray<FDungeonLocation> AdvanceClearing(UPARAM(ref) TArray<FDungeonLocation>& Locations, const TArray<int32>& WorkerCells, int32 GridSide, float Seconds);

	/**
	 * Runs the eggs in every found infested cave. MonsterCells and MonsterIdx are parallel, as in
	 * BP_DungeonGrid. Returns the index of the worker a hatchling just killed, or -1; at most one per call.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Map")
	static int32 AdvanceHatching(UPARAM(ref) TArray<FDungeonLocation>& Locations, const TArray<int32>& WorkerCells, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx, int32 GridSide, float Seconds);

	/** Counts down to the ghosts in every found cathedral that isn't cleansed. Returns the places where they woke during this call. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Map")
	static TArray<FDungeonLocation> AdvanceHaunting(UPARAM(ref) TArray<FDungeonLocation>& Locations, float Seconds);

	/** True while ghosts are awake in this place. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static bool IsHaunted(const FDungeonLocation& Location);

	/** True when a place shows its scenery: once found, until cleared. A cathedral keeps its scenery for good. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static bool ShowsScenery(const FDungeonLocation& Location);

	/**
	 * Where the fog hints at hidden places: X and Y are the square beside the place that faces the nearest
	 * clear ground (or the nearest fog beside it, once that square is clear), Z how strong the hint is (0-1). Places too far from clear ground give nothing.
	 */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static TArray<FVector> GetFogHints(const TArray<FDungeonLocation>& Locations, const TArray<bool>& Revealed, int32 GridSide);

	/** True when this is a found vein of ore, which workers mine and never use up. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static bool CanWorkersMine(const FDungeonLocation& Location);

	/** Mana per second coming from every found vein. WorkerCells is as in AdvanceClearing. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static float GetVeinIncome(const TArray<FDungeonLocation>& Locations, const TArray<int32>& WorkerCells, int32 GridSide);

	/** Extra workers the player may own because of the veins found so far. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Map")
	static int32 GetWorkerLimitBonus(const TArray<FDungeonLocation>& Locations);
};
