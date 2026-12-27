// Copyright Epic Games, Inc. All Rights Reserved.

#include "Denizen/DungeonWorkerLibrary.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Map/DungeonMapLibrary.h"
#include "Materials/MaterialInstance.h"

namespace DungeonWorkerPrivate
{
	constexpr int32 FloorSide = 4;
	const FIntPoint Sides[] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	/** Same pace as BP_DungeonGrid.MoveMonster. */
	constexpr float StepSpeed = 160.0f;

	/** At a wall, one stretch in three is spent on the floor in front of it. */
	constexpr float StretchSeconds = 9.0f;

	/** Rocks taller than this are walls, not steps. */
	constexpr float TallestStep = 160.0f;

	/** A body is lifted clear of any rock under its middle, then eased down over this much more, so it climbs rather than pops. */
	constexpr float SmallestFoot = 25.0f;
	constexpr float LargestFoot = 60.0f;
	constexpr float ClimbLength = 35.0f;

	/** Scenery that is solid enough to stand on. Crystals, tents and plants are not. */
	bool IsRock(const UStaticMesh* Mesh)
	{
		const FString Name = Mesh != nullptr ? Mesh->GetName() : FString();
		return Name.StartsWith(TEXT("SM_rock_")) || Name.StartsWith(TEXT("SM_stone_")) || Name.StartsWith(TEXT("SM_ground_detail_")) || Name == TEXT("SM_RatNest_Burrow");
	}

	/** How much of a body may be under water. Small ones float up to this; tall ones just wade on the bottom. */
	constexpr float WadeShare = 0.35f;

	/** The flat discs and slabs that BP_DungeonGrid lays as pools and their beds. */
	bool IsPoolPart(const UStaticMesh* Mesh)
	{
		return Mesh != nullptr && Mesh->GetPathName().StartsWith(TEXT("/Engine/BasicShapes/"));
	}

	bool IsWater(const UStaticMeshComponent& Part)
	{
		const UMaterialInterface* Material = Part.GetMaterial(0);

		while (Material != nullptr && !Material->GetName().Contains(TEXT("water")))
		{
			const UMaterialInstance* Instance = Cast<UMaterialInstance>(Material);
			Material = Instance != nullptr ? Instance->Parent.Get() : nullptr;
		}

		return Material != nullptr;
	}

	/** Height of the rocks, pool beds and water above Floor under a body whose middle is Foot wide. Sink is how deep it sits in water. */
	float RockHeight(const TArray<UStaticMeshComponent*>& Rocks, const TArray<UStaticMeshComponent*>& Water, const FVector& Floor, const float Foot, const float Sink)
	{
		const float Reach = Foot + ClimbLength;
		float Best = 0.0f;

		for (UStaticMeshComponent* Rock : Rocks)
		{
			if (FMath::Abs(Rock->Bounds.Origin.X - Floor.X) > Rock->Bounds.BoxExtent.X + Reach || FMath::Abs(Rock->Bounds.Origin.Y - Floor.Y) > Rock->Bounds.BoxExtent.Y + Reach)
			{
				continue;
			}

			for (int32 Ring = 0; Ring <= 4; ++Ring)
			{
				const float Out = Reach * Ring / 4.0f;
				const float Weight = FMath::Clamp((Reach - Out) / ClimbLength, 0.0f, 1.0f);
				const int32 Points = Ring == 0 ? 1 : 12;

				for (int32 Point = 0; Point < Points && Weight > 0.0f; ++Point)
				{
					const FVector At = Floor + FVector(Out, 0.0f, 0.0f).RotateAngleAxis(360.0f * Point / Points, FVector::UpVector);
					FHitResult Hit;

					if (Rock->LineTraceComponent(Hit, At + FVector(0.0f, 0.0f, TallestStep + 50.0f), At, FCollisionQueryParams(SCENE_QUERY_STAT(StandOnRocks), true)))
					{
						const float Under = Water.Contains(Rock) ? Sink : 0.0f;
						Best = FMath::Max(Best, Weight * static_cast<float>(Hit.ImpactPoint.Z - Floor.Z - Under));
					}
				}
			}
		}

		return Best;
	}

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

void UDungeonWorkerLibrary::StandOnRocks(const TArray<USkeletalMeshComponent*>& Bodies, const TArray<FVector>& MonsterPos, const TArray<USceneComponent*>& Scenery)
{
	using namespace DungeonWorkerPrivate;

	if (Bodies.IsEmpty() || Bodies.Num() != MonsterPos.Num())
	{
		return;
	}

	TArray<UStaticMeshComponent*> Rocks;
	TArray<UStaticMeshComponent*> Water;

	for (USceneComponent* Part : Scenery)
	{
		UStaticMeshComponent* Rock = Cast<UStaticMeshComponent>(Part);

		if (Rock == nullptr || (!IsRock(Rock->GetStaticMesh()) && !IsPoolPart(Rock->GetStaticMesh())) || Rock->GetOwner() == nullptr
			|| Rock->Bounds.Origin.Z + Rock->Bounds.BoxExtent.Z - Rock->GetOwner()->GetActorLocation().Z > TallestStep)
		{
			continue;
		}

		// Solid to the feet only: clicks and everything else still pass straight through.
		if (Rock->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			Rock->SetCollisionResponseToAllChannels(ECR_Ignore);
			Rock->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}

		Rocks.Add(Rock);

		if (IsPoolPart(Rock->GetStaticMesh()) && IsWater(*Rock))
		{
			Water.Add(Rock);
		}
	}

	for (int32 Monster = 0; Monster < Bodies.Num(); ++Monster)
	{
		USkeletalMeshComponent* Body = Bodies[Monster];

		if (Body == nullptr || Body->GetOwner() == nullptr)
		{
			continue;
		}

		const FVector Floor = Body->GetOwner()->GetActorTransform().TransformPosition(MonsterPos[Monster]);
		const float Foot = FMath::Clamp<float>(0.5f * FMath::Min(Body->Bounds.BoxExtent.X, Body->Bounds.BoxExtent.Y), SmallestFoot, LargestFoot);
		FVector Stand = Body->GetRelativeLocation();

		const USkeletalMesh* Mesh = Body->GetSkeletalMeshAsset();
		const float Tall = Mesh != nullptr ? static_cast<float>(2.0 * Mesh->GetBounds().BoxExtent.Z * Body->GetComponentScale().Z) : 0.0f;
		Stand.Z = MonsterPos[Monster].Z + RockHeight(Rocks, Water, Floor, Foot, WadeShare * Tall);

		if (!Stand.Equals(Body->GetRelativeLocation(), 0.1f))
		{
			Body->SetRelativeLocation(Stand);
		}
	}
}

FVector UDungeonWorkerLibrary::GetStandingPlace(const TArray<USkeletalMeshComponent*>& Bodies, const int32 Monster)
{
	return Bodies.IsValidIndex(Monster) && Bodies[Monster] != nullptr ? Bodies[Monster]->GetRelativeLocation() : FVector::ZeroVector;
}
