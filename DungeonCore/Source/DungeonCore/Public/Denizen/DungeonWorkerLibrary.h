// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Map/DungeonMapTypes.h"
#include "DungeonWorkerLibrary.generated.h"

class UAnimationAsset;
class UAnimSequence;
class USceneComponent;
class USkeletalMeshComponent;

/** How one family's workers work. */
USTRUCT(BlueprintType)
struct FDungeonWorkSwing
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Work")
	TObjectPtr<UAnimSequence> Wall;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Work")
	TObjectPtr<UAnimSequence> Floor;

	/** How far ahead of the worker the tool lands on a wall, at the size used in the game. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Work")
	float Reach = 80.0f;
};

/** Shows workers at work. The work itself is counted in UDungeonMapLibrary. */
UCLASS()
class DUNGEONCORE_API UDungeonWorkerLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Which way each monster faces to work: 0-3 for the wall on +X, +Y, -X or -Y, 4 for the floor when no
	 * wall is near, -1 when it has no job. Only workers standing still in a place that takes workers
	 * have one, and only as many as count toward it. Cells is BP_DungeonGrid.Cells, 0 being rock.
	 */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Worker")
	static TArray<int32> GetWorkSides(const TArray<FDungeonLocation>& Locations, const TArray<int32>& Cells, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx, const TArray<bool>& MonsterMoving, int32 GridSide);

	/**
	 * Steps every worker with a job up to its wall and has it swing, and puts the rest back to idle.
	 * The monster arrays are parallel, as in BP_DungeonGrid; Swings has one entry per family, and
	 * Idles, Walks and Yaws one per MonsterIdx value.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Worker")
	static void ShowWork(const TArray<int32>& Sides, const TArray<USkeletalMeshComponent*>& Bodies, UPARAM(ref) TArray<FVector>& MonsterPos, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx, const TArray<bool>& MonsterMoving, const TArray<FDungeonWorkSwing>& Swings, const TArray<UAnimationAsset*>& Idles, const TArray<UAnimationAsset*>& Walks, const TArray<double>& Yaws, int32 GridSide, float CellSize, float Seconds);

	/**
	 * Lifts every monster onto the rocks it is standing in, has it wade in pools with most of its body showing,
	 * and sets it back on the floor elsewhere. Only the body moves: MonsterPos stays at floor height. Scenery is
	 * BP_DungeonGrid.DressParts; anything but rock and pools is ignored.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Worker")
	static void StandOnRocks(const TArray<USkeletalMeshComponent*>& Bodies, const TArray<FVector>& MonsterPos, const TArray<USceneComponent*>& Scenery);

	/** Where a monster's body stands, rocks included, relative to the dungeon. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Worker")
	static FVector GetStandingPlace(const TArray<USkeletalMeshComponent*>& Bodies, int32 Monster);
};
