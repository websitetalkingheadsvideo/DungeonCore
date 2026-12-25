// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Denizen/DungeonSneakerTypes.h"
#include "GameFramework/Actor.h"
#include "DungeonSneaker.generated.h"

class UAnimSequence;
class USkeletalMesh;
class USkeletalMeshComponent;

/**
 * A denizen that hunts unseen. Gollum is the first: he leaves his island, looks for a worker or
 * minion with nobody near it, kills it and runs home.
 *
 * He has no tick of his own. BP_DungeonGrid calls Advance with its live arrays, so he stops with
 * the rest of the dungeon and never holds a second copy of where the monsters are.
 */
UCLASS()
class DUNGEONCORE_API ADungeonSneaker : public AActor
{
	GENERATED_BODY()

public:
	ADungeonSneaker();

	/** Gives him a body. FacingYaw turns the mesh so it looks the way he walks. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	void SetBody(USkeletalMesh* Mesh, UAnimSequence* Idle, UAnimSequence* Walk, UAnimSequence* Attack, float Scale, float FacingYaw);

	/** Tells him the shape of the grid. GridCenter is the world location of the middle square. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	void SetGrid(int32 InGridSide, float InCellSize, FVector InGridCenter);

	/** Puts him at home, resting FirstRestSeconds before his first hunt. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	void Wake(int32 InHomeCell);

	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	void Restore(const FDungeonSneakerSave& Save);

	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	FDungeonSneakerSave GetSave() const;

	/**
	 * Runs him for Seconds, stopping early when something happens so the caller can react first.
	 * MonsterIdx is family * 4 + tier, matching MonsterCells entry for entry.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Denizen")
	EDungeonSneakerEvent Advance(float Seconds, const TArray<int32>& Cells, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx, int32& OutVictim);

	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	EDungeonSneakerState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	int32 GetCell() const { return Cell; }

	/** True while the player can see him. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Denizen")
	bool IsShown() const { return ShowLeft > 0.0f; }

	/** Chance that a monster notices him, rolled once each time he comes near one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sneak", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SpotChance = 0.05f;

	/** Chance per square walked that the player catches a glimpse of him. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sneak", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GlimpseChance = 0.02f;

	/** How near, in squares, counts as near: for being noticed and for prey not being alone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sneak")
	int32 NearSquares = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunt")
	float SecondsPerSquare = 1.6f;

	/** He runs when he flees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunt")
	float FleeSecondsPerSquare = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunt")
	float FirstRestSeconds = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunt")
	float RestSeconds = 180.0f;

private:
	EDungeonSneakerEvent Step(float Seconds, const TArray<int32>& Cells, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx, int32& OutVictim);

	/** Squares between two cells on the longer axis. */
	int32 Distance(int32 A, int32 B) const;

	/** Steps from every open square to Goal, -1 where it can't be reached. */
	TArray<int32> Flood(const TArray<int32>& Cells, int32 Goal) const;

	/** Nearest worker or minion with nobody near it, as an index into MonsterCells. */
	int32 FindLonePrey(const TArray<int32>& Cells, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx) const;

	/** Any worker or minion within reach, nearest first. */
	int32 FindVictim(const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx) const;

	/** Starts walking one square toward Goal. False when he is there or can't get there. */
	bool StepToward(const TArray<int32>& Cells, int32 Goal);

	void Flee(float ShowSeconds);
	void Play(UAnimSequence* Sequence, bool bLoop);
	void UpdateBody();
	FVector CellToWorld(int32 InCell) const;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY()
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> WalkAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> AttackAnim;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Playing;

	EDungeonSneakerState State = EDungeonSneakerState::Resting;
	int32 GridSide = 0;
	float CellSize = 300.0f;
	FVector GridCenter = FVector::ZeroVector;
	int32 HomeCell = INDEX_NONE;
	int32 Cell = INDEX_NONE;
	int32 NextCell = INDEX_NONE;

	/** 0 to 1 of the way from Cell to NextCell. */
	float Walked = 0.0f;
	float RestLeft = 0.0f;
	float StrikeLeft = 0.0f;
	float ShowLeft = 0.0f;
	int32 NearLast = 0;
};
