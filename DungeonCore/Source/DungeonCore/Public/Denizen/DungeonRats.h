// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Map/DungeonMapTypes.h"
#include "DungeonRats.generated.h"

class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;
class UTextRenderComponent;

/**
 * Every rat in the dungeon: one pack for each found nest that isn't cleared. A pack runs in and out of
 * its burrows, and every so often goes for the nearest unguarded generator and chews it until it stops.
 *
 * It has no tick of its own. BP_DungeonGrid calls Run with its live arrays, so the rats stop with the
 * dungeon. What must be saved (the rest left and the chewed generators) lives in the nest's FDungeonLocation.
 */
UCLASS()
class DUNGEONCORE_API ADungeonRats : public AActor
{
	GENERATED_BODY()

public:
	ADungeonRats();

	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	void SetBody(USkeletalMesh* InMesh, UAnimSequence* InRun);

	/**
	 * Runs the packs and the repairs for Seconds. The arrays are BP_DungeonGrid's own; WorkerCells is one
	 * entry per worker that has stopped walking. Returns the alert to show, empty for none.
	 * OutAdvice is what Will should say about it. OutManaChange is what to add to the mana made per second.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	FString Run(float Seconds, UPARAM(ref) TArray<FDungeonLocation>& Locations, const TArray<int32>& Cells, const TArray<int32>& Placed, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx, const TArray<int32>& WorkerCells, int32 InGridSide, float InCellSize, FVector InGridCenter, FString& OutAdvice, int32& OutManaChange);

	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	int32 GetPackCount() const { return Packs.Num(); }

	/** The generator a pack is after or chewing, or -1 while it is at home or running back. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	int32 GetPackTarget(int32 Pack) const;

	/** The square the front rat of a pack is on. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	int32 GetPackCell(int32 Pack) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rats", meta = (ClampMin = "1"))
	int32 RatsPerPack = 6;

	/** In world units a second. The run clip's feet stop sliding at about this speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rats")
	float RunSpeed = 155.0f;

private:
	enum class EPackState : uint8
	{
		Home,
		Raiding,
		Chewing,
		Returning
	};

	struct FPack
	{
		/** Lowest square of the nest, which is how a pack finds its place in the list again. */
		FIntPoint Nest = FIntPoint::ZeroValue;
		EPackState State = EPackState::Home;
		FVector Front = FVector::ZeroVector;

		/** Where the front rat has been, newest last. The rest follow in its steps. */
		TArray<FVector> Trail;
		int32 LoopPoint = 0;
		int32 NextCell = INDEX_NONE;
		int32 Target = INDEX_NONE;
		float Chewed = 0.0f;
		float Angle = 0.0f;
	};

	void MatchPacks(const TArray<FDungeonLocation>& Locations);
	void StepPack(FPack& Pack, FDungeonLocation& Nest, float Seconds, const TArray<FDungeonLocation>& Locations, const TArray<int32>& Cells, const TArray<int32>& Placed, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx);
	void StepRepairs(TArray<FDungeonLocation>& Locations, float Seconds, const TArray<int32>& Placed, const TArray<int32>& WorkerCells);

	/** Nearest generator a pack at From can reach that works and has no guard, or -1. */
	int32 FindGenerator(int32 From, const TArray<FDungeonLocation>& Locations, const TArray<int32>& Cells, const TArray<int32>& Placed, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx) const;
	bool IsGuarded(int32 Cell, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx) const;

	/** The run around a nest, through the burrow in each corner. */
	TArray<FVector> GetLoop(const FDungeonLocation& Nest) const;

	/** Moves the front rat toward Goal. True once it is there. */
	bool MoveFront(FPack& Pack, const FVector& Goal, float Distance) const;

	/** Moves the front rat one square nearer Goal. False when there is no way. */
	bool FollowCells(FPack& Pack, const TArray<int32>& Steps, float Distance) const;

	void ShowRats();
	void ShowLabels(const TArray<FDungeonLocation>& Locations);
	void Tell(const FString& Alert, const FString& Advice);

	int32 Apart(int32 A, int32 B) const;
	int32 WorldToCell(const FVector& Where) const;
	FVector CellToWorld(int32 Cell) const;

	TArray<FPack> Packs;

	/** RatsPerPack for each entry in Packs. */
	UPROPERTY()
	TArray<TObjectPtr<USkeletalMeshComponent>> Bodies;

	/** One over each chewed generator. */
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> Labels;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> RunAnim;

	int32 GridSide = 0;
	float CellSize = 300.0f;
	FVector GridCenter = FVector::ZeroVector;

	/** Gathered during one call to Run. */
	FString LastAlert;
	FString LastAdvice;
	int32 ManaChange = 0;
};
