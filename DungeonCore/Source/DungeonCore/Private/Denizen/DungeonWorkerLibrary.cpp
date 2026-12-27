// Copyright Epic Games, Inc. All Rights Reserved.

#include "Denizen/DungeonWorkerLibrary.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Map/DungeonMapLibrary.h"

namespace DungeonWorkerPrivate
{
	constexpr int32 FloorSide = 4;
	const FIntPoint Sides[] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	/** Same pace as BP_DungeonGrid.MoveMonster. */
	constexpr float StepSpeed = 160.0f;

	/** At a wall, one stretch in three is spent on the floor in front of it. */
	constexpr float StretchSeconds = 9.0f;

	/** Four tiers to a family; the first is the worker. */
	bool IsWorker(const int32 MonsterIndex)
	{
		return MonsterIndex % 4 == 0;
	}

	/** Starts a clip on a body unless it is playing already. Workers start out of step with each other. */
	void Play(USkeletalMeshComponent& Body, UAnimationAsset* Sequence, const int32 Worker, const bool bVary)
	{
		UAnimSingleNodeInstance* Instance = Body.GetSingleNodeInstance();

		if (Sequence == nullptr || (Instance != nullptr && Instance->GetCurrentAsset() == Sequence))
		{
			return;
		}

		const USkeletalMesh* Mesh = Body.GetSkeletalMeshAsset();

		// A rare body has its own skeleton, which these clips would twist.
		if (Mesh == nullptr || Mesh->GetSkeleton() != Sequence->GetSkeleton())
		{
			return;
		}

		Body.PlayAnimation(Sequence, true);

		if (bVary)
		{
			Body.SetPosition(Sequence->GetPlayLength() * FMath::Frac(0.37f * Worker), false);
			Body.SetPlayRate(0.92f + 0.16f * FMath::Frac(0.61f * Worker));
		}
		else
		{
			Body.SetPlayRate(1.0f);
		}
	}
}

TArray<int32> UDungeonWorkerLibrary::GetWorkSides(
	const TArray<FDungeonLocation>& Locations,
	const TArray<int32>& Cells,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx,
	const TArray<bool>& MonsterMoving,
	const int32 GridSide
)
{
	using namespace DungeonWorkerPrivate;

	TArray<int32> Result;
	Result.Init(INDEX_NONE, MonsterCells.Num());

	if (GridSide <= 0 || Cells.Num() != GridSide * GridSide || MonsterIdx.Num() != MonsterCells.Num() || MonsterMoving.Num() != MonsterCells.Num())
	{
		return Result;
	}

	for (const FDungeonLocation& Location : Locations)
	{
		if (!UDungeonMapLibrary::CanWorkersClear(Location) && !UDungeonMapLibrary::CanWorkersMine(Location))
		{
			continue;
		}

		const TArray<int32> Footprint = UDungeonMapLibrary::GetLocationCells(Location, GridSide);
		int32 Room = UDungeonMapLibrary::GetMaxWorkers(Location);

		for (int32 Monster = 0; Monster < MonsterCells.Num() && Room > 0; ++Monster)
		{
			const int32 Cell = MonsterCells[Monster];

			if (!IsWorker(MonsterIdx[Monster]) || MonsterMoving[Monster] || !Footprint.Contains(Cell))
			{
				continue;
			}

			--Room;
			TArray<int32, TInlineAllocator<4>> Walls;

			for (int32 Side = 0; Side < UE_ARRAY_COUNT(Sides); ++Side)
			{
				const int32 X = Cell % GridSide + Sides[Side].X;
				const int32 Y = Cell / GridSide + Sides[Side].Y;

				if (X >= 0 && Y >= 0 && X < GridSide && Y < GridSide && Cells[Y * GridSide + X] == 0)
				{
					Walls.Add(Side);
				}
			}

			Result[Monster] = Walls.IsEmpty() ? FloorSide : Walls[Monster % Walls.Num()];
		}
	}

	return Result;
}

void UDungeonWorkerLibrary::ShowWork(
	const TArray<int32>& Sides,
	const TArray<USkeletalMeshComponent*>& Bodies,
	TArray<FVector>& MonsterPos,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx,
	const TArray<bool>& MonsterMoving,
	const TArray<FDungeonWorkSwing>& Swings,
	const TArray<UAnimationAsset*>& Idles,
	const TArray<UAnimationAsset*>& Walks,
	const TArray<double>& Yaws,
	const int32 GridSide,
	const float CellSize,
	const float Seconds
)
{
	using namespace DungeonWorkerPrivate;

	const int32 Count = Bodies.Num();

	if (Sides.Num() != Count || MonsterPos.Num() != Count || MonsterCells.Num() != Count || MonsterIdx.Num() != Count || MonsterMoving.Num() != Count)
	{
		return;
	}

	for (int32 Monster = 0; Monster < Count; ++Monster)
	{
		USkeletalMeshComponent* Body = Bodies[Monster];
		const int32 Index = MonsterIdx[Monster];

		if (Body == nullptr || !IsWorker(Index) || MonsterMoving[Monster] || !Swings.IsValidIndex(Index / 4) || !Idles.IsValidIndex(Index) || !Walks.IsValidIndex(Index) || !Yaws.IsValidIndex(Index))
		{
			continue;
		}

		const FDungeonWorkSwing& Swing = Swings[Index / 4];
		const int32 Side = Sides[Monster];

		if (Side == INDEX_NONE)
		{
			UAnimSingleNodeInstance* Instance = Body->GetSingleNodeInstance();
			const UAnimationAsset* Current = Instance != nullptr ? Instance->GetCurrentAsset() : nullptr;

			if (Current != nullptr && (Current == Swing.Wall || Current == Swing.Floor || Current == Walks[Index]))
			{
				Play(*Body, Idles[Index], Monster, false);
			}

			continue;
		}

		if (Side == FloorSide)
		{
			Play(*Body, Swing.Floor, Monster, true);
			continue;
		}

		// Stand where the tool just reaches the wall, keeping its place along the wall.
		const FIntPoint Way = DungeonWorkerPrivate::Sides[Side];
		const float Half = (GridSide - 1) * 0.5f;
		const FVector Center((MonsterCells[Monster] % GridSide - Half) * CellSize, (MonsterCells[Monster] / GridSide - Half) * CellSize, 0.0f);
		const float Ahead = CellSize * 0.5f - Swing.Reach;
		FVector Goal = MonsterPos[Monster];
		(Way.X != 0 ? Goal.X : Goal.Y) = Way.X != 0 ? Center.X + Way.X * Ahead : Center.Y + Way.Y * Ahead;

		const bool bThere = MonsterPos[Monster].Equals(Goal, 1.0f);
		MonsterPos[Monster] = FMath::VInterpConstantTo(MonsterPos[Monster], Goal, Seconds, StepSpeed);

		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(static_cast<double>(Way.Y), static_cast<double>(Way.X))) - Yaws[Index];
		Body->SetRelativeLocationAndRotation(MonsterPos[Monster], FRotator(0.0, Yaw, 0.0));

		const double Now = Body->GetWorld() != nullptr ? Body->GetWorld()->GetTimeSeconds() : 0.0;
		const bool bFloor = (FMath::FloorToInt32(Now / StretchSeconds) + Monster) % 3 == 2;
		UAnimationAsset* Work = bFloor ? Swing.Floor.Get() : Swing.Wall.Get();
		Play(*Body, bThere ? Work : Walks[Index], Monster, bThere);
	}
}
