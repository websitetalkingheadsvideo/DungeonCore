// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Run/DungeonRunSettings.h"
#include "DungeonRunSettingsSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDungeonRunSettingsChanged);

/**
 * Single owner of the map size chosen before the dungeon exists.
 *
 * Randomness is NOT owned here - there is one Randomness value, it lives on BP_DungeonGrid /
 * FDungeonSnapshot, and the event scheduler is handed it rather than keeping a second copy.
 *
 * Lives on the game instance for the same reason UDungeonDifficultySubsystem does: BP_DungeonGrid
 * calls InitGrid from BeginPlay and guards it with bDungeonBuilt, so a value written after the
 * actor spawns would arrive too late to size the grid. WBP_NewGame sets these before
 * SpawnActorFromClass, and BP_DungeonGrid reads them inside InitGrid.
 *
 * The values are persisted by BP_DungeonGrid inside FDungeonSnapshot - this subsystem never
 * touches a save slot itself.
 *
 * The run seed lives here for the same reason: the map is generated from it inside InitGrid, so it
 * has to exist before the grid actor does. It is rolled once per run and never re-rolled, so a
 * stratum generated at core level 7 matches the one the same save would have generated at level 4.
 */
UCLASS()
class DUNGEONCORE_API UDungeonRunSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ---- Map size --------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Dungeon|RunSettings")
	EDungeonMapSize GetMapSize() const { return MapSize; }

	/** Same value as the card's button index (0 Small, 1 Medium, 2 Large). */
	UFUNCTION(BlueprintPure, Category = "Dungeon|RunSettings")
	int32 GetMapSizeIndex() const { return static_cast<int32>(MapSize); }

	/** Side of the dig envelope in blocks: 25 / 35 / 49. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|RunSettings")
	int32 GetGridSide() const { return DungeonRunSettings::GetBoundsSide(MapSize); }

	/** Written by WBP_NewGame on Start Game and by BP_DungeonGrid when a slot is loaded. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RunSettings")
	void SetMapSize(const EDungeonMapSize InMapSize);

	/** Index form for UI code; anything outside 0..2 falls back to Medium. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RunSettings")
	void SetMapSizeFromIndex(const int32 InIndex);

	// ---- Run seed --------------------------------------------------------

	/**
	 * The run's single seed. Every map layout comes from this plus a stratum index, so the same
	 * seed always rebuilds the same mountain. Internal: nothing shows it on the New Game card.
	 *
	 * Logs an Error when no seed has been rolled or restored yet, because a layout generated from
	 * an unset seed would silently differ from the one the save slot describes.
	 */
	UFUNCTION(BlueprintPure, Category = "Dungeon|RunSettings")
	int32 GetRunSeed() const;

	/** True once RollRunSeed or SetRunSeed has run for this run. Check before generating a layout. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|RunSettings")
	bool HasRunSeed() const { return bHasRunSeed; }

	/**
	 * Rolls a fresh seed and returns it. Called by WBP_NewGame on Start Game, before
	 * SpawnActorFromClass, so InitGrid can read it. Always a non-negative value.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RunSettings")
	int32 RollRunSeed();

	/** Restores the seed a slot carries. Called by BP_DungeonGrid.ApplySnapshot before Rebuild. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RunSettings")
	void SetRunSeed(const int32 InRunSeed);

	UPROPERTY(BlueprintAssignable, Category = "Dungeon|RunSettings")
	FDungeonRunSettingsChanged OnRunSettingsChanged;

protected:
	UPROPERTY(Transient)
	EDungeonMapSize MapSize = EDungeonMapSize::Medium;

	/** Zero until rolled or restored; bHasRunSeed is what says whether it means anything. */
	UPROPERTY(Transient)
	int32 RunSeed = 0;

	UPROPERTY(Transient)
	bool bHasRunSeed = false;
};
