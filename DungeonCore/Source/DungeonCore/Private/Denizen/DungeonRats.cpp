// Copyright Epic Games, Inc. All Rights Reserved.

#include "Denizen/DungeonRats.h"

#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Denizen/DungeonGridPath.h"
#include "DungeonCore.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Map/DungeonMapLibrary.h"
#include "Map/DungeonMapSettings.h"

namespace DungeonRatsPrivate
{
	/** Longest slice simulated at once, so a slow frame can't carry a pack past a guard. */
	constexpr float MaxStep = 0.1f;

	/** Gap between one rat and the next, and how far each strays to the side of the one ahead. */
	constexpr float RatGap = 46.0f;
	constexpr float Stray = 9.0f;

	/** How far back along the trail a rat looks to know which way it faces. */
	constexpr float NoseToTail = 14.0f;
	constexpr float TrailSpacing = 6.0f;

	/** Where the burrows of BP_DungeonGrid.DressRatNest stand, in squares from the middle, and half their length. */
	constexpr float BurrowOffset = 1.23f;
	constexpr float BurrowHalfLength = 84.0f;
	constexpr float BurrowBend = 20.0f;

	/** How far out from a generator they circle while chewing, in squares. */
	constexpr float ChewRadius = 0.44f;

	constexpr float LabelHeight = 250.0f;

	bool IsNest(const FDungeonLocation& Location)
	{
		return Location.Type == EDungeonLocationType::RatNest && Location.bRevealed && !Location.bCleared;
	}

	const TCHAR* ItemName(const int32 Item)
	{
		return Item == DungeonMapSettings::ManaGeneratorItem ? TEXT("MANA GENERATOR") : TEXT("MONSTER GENERATOR");
	}
}

ADungeonRats::ADungeonRats()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ADungeonRats::SetBody(USkeletalMesh* InMesh, UAnimSequence* InRun)
{
	if (InMesh == nullptr || InRun == nullptr)
	{
		UE_LOG(LogDungeonCore, Error, TEXT("Rats are missing their mesh or run animation"));
		return;
	}

	Mesh = InMesh;
	RunAnim = InRun;
}

int32 ADungeonRats::GetPackTarget(const int32 Pack) const
{
	return Packs.IsValidIndex(Pack) ? Packs[Pack].Target : INDEX_NONE;
}

int32 ADungeonRats::GetPackCell(const int32 Pack) const
{
	return Packs.IsValidIndex(Pack) ? WorldToCell(Packs[Pack].Front) : INDEX_NONE;
}

FString ADungeonRats::Run(
	const float Seconds,
	TArray<FDungeonLocation>& Locations,
	const TArray<int32>& Cells,
	const TArray<int32>& Placed,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx,
	const TArray<int32>& WorkerCells,
	const int32 InGridSide,
	const float InCellSize,
	const FVector InGridCenter,
	FString& OutAdvice,
	int32& OutManaChange
)
{
	using namespace DungeonRatsPrivate;

	OutAdvice.Reset();
	OutManaChange = 0;

	if (InGridSide <= 0 || Cells.Num() != InGridSide * InGridSide || Placed.Num() != Cells.Num() || MonsterCells.Num() != MonsterIdx.Num())
	{
		return FString();
	}

	GridSide = InGridSide;
	CellSize = InCellSize;
	GridCenter = InGridCenter;
	LastAlert.Reset();
	LastAdvice.Reset();
	ManaChange = 0;

	MatchPacks(Locations);

	for (float Left = Seconds; Left > 0.0f; Left -= MaxStep)
	{
		const float Step = FMath::Min(Left, MaxStep);

		for (FPack& Pack : Packs)
		{
			FDungeonLocation* Nest = Locations.FindByPredicate([&Pack](const FDungeonLocation& Location)
			{
				return IsNest(Location) && Location.X == Pack.Nest.X && Location.Y == Pack.Nest.Y;
			});

			if (Nest != nullptr)
			{
				StepPack(Pack, *Nest, Step, Locations, Cells, Placed, MonsterCells, MonsterIdx);
			}
		}

		StepRepairs(Locations, Step, Placed, WorkerCells);
	}

	ShowRats();
	ShowLabels(Locations);

	OutAdvice = LastAdvice;
	OutManaChange = ManaChange;
	return LastAlert;
}

void ADungeonRats::MatchPacks(const TArray<FDungeonLocation>& Locations)
{
	const TArray<FDungeonLocation> Nests = Locations.FilterByPredicate(&DungeonRatsPrivate::IsNest);

	Packs.RemoveAll([&Nests](const FPack& Pack)
	{
		return !Nests.ContainsByPredicate([&Pack](const FDungeonLocation& Nest) { return Nest.X == Pack.Nest.X && Nest.Y == Pack.Nest.Y; });
	});

	for (const FDungeonLocation& Nest : Nests)
	{
		if (!Packs.ContainsByPredicate([&Nest](const FPack& Pack) { return Nest.X == Pack.Nest.X && Nest.Y == Pack.Nest.Y; }))
		{
			FPack& Pack = Packs.AddDefaulted_GetRef();
			Pack.Nest = FIntPoint(Nest.X, Nest.Y);
			Pack.Front = GetLoop(Nest)[0];
		}
	}
}

void ADungeonRats::StepPack(
	FPack& Pack,
	FDungeonLocation& Nest,
	const float Seconds,
	const TArray<FDungeonLocation>& Locations,
	const TArray<int32>& Cells,
	const TArray<int32>& Placed,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx
)
{
	using namespace DungeonRatsPrivate;

	const float Distance = RunSpeed * Seconds;

	if (Pack.State == EPackState::Home)
	{
		const TArray<FVector> Loop = GetLoop(Nest);

		if (MoveFront(Pack, Loop[Pack.LoopPoint % Loop.Num()], Distance))
		{
			Pack.LoopPoint = (Pack.LoopPoint + 1) % Loop.Num();
		}

		Nest.RatRest -= Seconds;

		if (Nest.RatRest <= 0.0f)
		{
			Pack.Target = FindGenerator(WorldToCell(Pack.Front), Locations, Cells, Placed, MonsterCells, MonsterIdx);
			Nest.RatRest = Pack.Target == INDEX_NONE ? DungeonMapSettings::RatRetrySeconds : 0.0f;

			if (Pack.Target != INDEX_NONE)
			{
				Pack.State = EPackState::Raiding;
				Pack.NextCell = INDEX_NONE;
				Tell(FString::Printf(TEXT("RATS ARE AFTER A %s"), ItemName(Placed[Pack.Target])), TEXT("Rats are loose! Put a minion or stronger by the generator to scare them off."));
			}
		}

		return;
	}

	if (Pack.State != EPackState::Returning)
	{
		const bool bGone = !DungeonMapSettings::IsGenerator(Placed[Pack.Target]) || UDungeonMapLibrary::IsChewed(Locations, Pack.Target);
		const bool bGuarded = !bGone && IsGuarded(Pack.Target, MonsterCells, MonsterIdx);

		if (bGuarded)
		{
			Tell(TEXT("THE RATS WERE SCARED OFF"), FString());
		}

		if (bGone || bGuarded)
		{
			Pack.State = EPackState::Returning;
			Pack.NextCell = INDEX_NONE;
			Pack.Target = INDEX_NONE;
		}
	}

	if (Pack.State == EPackState::Raiding)
	{
		const TArray<int32> Steps = DungeonGridPath::Flood(Cells, GridSide, Pack.Target);
		const int32 At = WorldToCell(Pack.Front);

		if (Pack.NextCell == INDEX_NONE && Steps.IsValidIndex(At) && (Steps[At] == 0 || Steps[At] == 1))
		{
			const FVector Out = Pack.Front - CellToWorld(Pack.Target);
			Pack.State = EPackState::Chewing;
			Pack.Chewed = 0.0f;
			Pack.Angle = FMath::Atan2(Out.Y, Out.X);
		}
		else if (!FollowCells(Pack, Steps, Distance))
		{
			Pack.State = EPackState::Returning;
			Pack.Target = INDEX_NONE;
		}

		return;
	}

	if (Pack.State == EPackState::Chewing)
	{
		const float Radius = ChewRadius * CellSize;
		const FVector Goal = CellToWorld(Pack.Target) + FVector(Radius * FMath::Cos(Pack.Angle), Radius * FMath::Sin(Pack.Angle), 0.0f);

		if (MoveFront(Pack, Goal, Distance))
		{
			Pack.Angle += Distance / Radius;
		}

		// The gnawing only counts once they are at it, not on the last stretch of the run there.
		if (FVector::Dist2D(Pack.Front, CellToWorld(Pack.Target)) <= Radius + Distance + 1.0f)
		{
			Pack.Chewed += Seconds;
		}

		if (Pack.Chewed >= DungeonMapSettings::RatChewSeconds)
		{
			const int32 Item = Placed[Pack.Target];
			FDungeonChewedItem& Chewed = Nest.Chewed.AddDefaulted_GetRef();
			Chewed.Cell = Pack.Target;
			Chewed.Item = Item;
			ManaChange -= Item == DungeonMapSettings::ManaGeneratorItem ? 1 : 0;
			Tell(FString::Printf(TEXT("RATS CHEWED THROUGH A %s"), ItemName(Item)), TEXT("That generator has stopped. Stand a worker beside it and it will be mended."));
			UE_LOG(LogDungeonCore, Log, TEXT("Rats chewed the generator at %d,%d"), Pack.Target % GridSide, Pack.Target / GridSide);

			Pack.State = EPackState::Returning;
			Pack.NextCell = INDEX_NONE;
			Pack.Target = INDEX_NONE;
		}

		return;
	}

	const int32 At = WorldToCell(Pack.Front);
	const bool bInNest = At != INDEX_NONE && UDungeonMapLibrary::GetLocationCells(Nest, GridSide).Contains(At);
	const int32 Middle = (Nest.Y + Nest.SizeY / 2) * GridSide + Nest.X + Nest.SizeX / 2;

	if (bInNest || !FollowCells(Pack, DungeonGridPath::Flood(Cells, GridSide, Middle), Distance))
	{
		const TArray<FVector> Loop = GetLoop(Nest);
		Pack.LoopPoint = 0;

		for (int32 Point = 1; Point < Loop.Num(); ++Point)
		{
			if (FVector::DistSquared2D(Loop[Point], Pack.Front) < FVector::DistSquared2D(Loop[Pack.LoopPoint], Pack.Front))
			{
				Pack.LoopPoint = Point;
			}
		}

		Pack.State = EPackState::Home;
		Pack.NextCell = INDEX_NONE;
		Nest.RatRest = DungeonMapSettings::RatRestSeconds;
	}
}

void ADungeonRats::StepRepairs(TArray<FDungeonLocation>& Locations, const float Seconds, const TArray<int32>& Placed, const TArray<int32>& WorkerCells)
{
	for (FDungeonLocation& Location : Locations)
	{
		for (int32 Index = Location.Chewed.Num() - 1; Index >= 0; --Index)
		{
			FDungeonChewedItem& Chewed = Location.Chewed[Index];
			const int32 Mana = Chewed.Item == DungeonMapSettings::ManaGeneratorItem ? 1 : 0;

			// Taken away while broken: removing it already took its mana off, so give back what the rats took.
			if (!Placed.IsValidIndex(Chewed.Cell) || Placed[Chewed.Cell] != Chewed.Item)
			{
				ManaChange += Mana;
				Location.Chewed.RemoveAt(Index);
				continue;
			}

			Chewed.bWorked = WorkerCells.ContainsByPredicate([this, &Chewed](const int32 Worker) { return Apart(Worker, Chewed.Cell) <= 1; });
			Chewed.Repaired += Chewed.bWorked ? Seconds : 0.0f;

			if (Chewed.Repaired >= DungeonMapSettings::RepairSeconds)
			{
				Tell(FString::Printf(TEXT("%s MENDED"), DungeonRatsPrivate::ItemName(Chewed.Item)), FString());
				ManaChange += Mana;
				Location.Chewed.RemoveAt(Index);
			}
		}
	}
}

int32 ADungeonRats::FindGenerator(
	const int32 From,
	const TArray<FDungeonLocation>& Locations,
	const TArray<int32>& Cells,
	const TArray<int32>& Placed,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx
) const
{
	const TArray<int32> Steps = DungeonGridPath::Flood(Cells, GridSide, From);
	int32 Best = INDEX_NONE;

	for (int32 Cell = 0; Cell < Placed.Num(); ++Cell)
	{
		if (DungeonMapSettings::IsGenerator(Placed[Cell])
			&& Steps[Cell] != INDEX_NONE
			&& (Best == INDEX_NONE || Steps[Cell] < Steps[Best])
			&& !UDungeonMapLibrary::IsChewed(Locations, Cell)
			&& !IsGuarded(Cell, MonsterCells, MonsterIdx))
		{
			Best = Cell;
		}
	}

	return Best;
}

bool ADungeonRats::IsGuarded(const int32 Cell, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx) const
{
	for (int32 Index = 0; Index < MonsterCells.Num(); ++Index)
	{
		// Four tiers to a family; the first is the worker, and rats don't fear workers.
		if (MonsterIdx[Index] % 4 != 0 && Apart(MonsterCells[Index], Cell) <= DungeonMapSettings::RatGuardSquares)
		{
			return true;
		}
	}

	return false;
}

TArray<FVector> ADungeonRats::GetLoop(const FDungeonLocation& Nest) const
{
	using namespace DungeonRatsPrivate;

	const FVector Middle = GridCenter + FVector(
		(Nest.X + Nest.SizeX * 0.5f - GridSide * 0.5f) * CellSize,
		(Nest.Y + Nest.SizeY * 0.5f - GridSide * 0.5f) * CellSize,
		0.0f
	);
	TArray<FVector> Loop;

	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const FVector Out = FVector::ForwardVector.RotateAngleAxis(45.0f + 90.0f * Corner, FVector::UpVector);
		const FVector Along = FVector::ForwardVector.RotateAngleAxis(135.0f + 90.0f * Corner, FVector::UpVector);
		const FVector Burrow = Middle + Out * (BurrowOffset * CellSize * UE_SQRT_2);

		for (const float Way : { -1.0f, -0.5f, 0.0f, 0.5f, 1.0f })
		{
			Loop.Add(Burrow + Along * (Way * BurrowHalfLength) + Out * (BurrowBend * FMath::Cos(Way * UE_HALF_PI)));
		}

		// Swing in off the wall on the way to the next corner.
		Loop.Add(Middle + FVector::ForwardVector.RotateAngleAxis(90.0f + 90.0f * Corner, FVector::UpVector) * (1.15f * CellSize));
	}

	return Loop;
}

bool ADungeonRats::MoveFront(FPack& Pack, const FVector& Goal, const float Distance) const
{
	const FVector Left = Goal - Pack.Front;
	const float Far = Left.Size2D();
	const bool bThere = Far <= Distance;

	Pack.Front = bThere ? Goal : Pack.Front + Left * (Distance / Far);

	if (Pack.Trail.IsEmpty() || FVector::Dist2D(Pack.Trail.Last(), Pack.Front) >= DungeonRatsPrivate::TrailSpacing)
	{
		Pack.Trail.Add(Pack.Front);
		const int32 Keep = FMath::CeilToInt32((RatsPerPack + 1) * DungeonRatsPrivate::RatGap / DungeonRatsPrivate::TrailSpacing);

		if (Pack.Trail.Num() > 2 * Keep)
		{
			Pack.Trail.RemoveAt(0, Pack.Trail.Num() - Keep);
		}
	}

	return bThere;
}

bool ADungeonRats::FollowCells(FPack& Pack, const TArray<int32>& Steps, const float Distance) const
{
	if (Pack.NextCell == INDEX_NONE)
	{
		Pack.NextCell = DungeonGridPath::NextCell(Steps, GridSide, WorldToCell(Pack.Front));

		if (Pack.NextCell == INDEX_NONE)
		{
			return false;
		}
	}

	if (MoveFront(Pack, CellToWorld(Pack.NextCell), Distance))
	{
		Pack.NextCell = INDEX_NONE;
	}

	return true;
}

void ADungeonRats::ShowRats()
{
	using namespace DungeonRatsPrivate;

	const int32 Count = Mesh != nullptr ? Packs.Num() * RatsPerPack : 0;

	while (Bodies.Num() > Count)
	{
		Bodies.Pop()->DestroyComponent();
	}

	while (Bodies.Num() < Count)
	{
		USkeletalMeshComponent* Rat = NewObject<USkeletalMeshComponent>(this);
		Rat->SetupAttachment(RootComponent);
		Rat->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Rat->SetSkeletalMeshAsset(Mesh);
		Rat->RegisterComponent();
		Rat->PlayAnimation(RunAnim, true);
		Rat->SetPosition(RunAnim->GetPlayLength() * FMath::Frac(0.37f * Bodies.Num()), false);
		Bodies.Add(Rat);
	}

	for (int32 Index = 0; Index < Bodies.Num(); ++Index)
	{
		const FPack& Pack = Packs[Index / RatsPerPack];
		const int32 Place = Index % RatsPerPack;

		// Walk back along the trail from the front rat.
		const auto At = [&Pack](float Back)
		{
			FVector Here = Pack.Front;

			for (int32 Point = Pack.Trail.Num() - 1; Point >= 0; --Point)
			{
				const float Gap = FVector::Dist2D(Here, Pack.Trail[Point]);

				if (Gap >= Back && Gap > UE_KINDA_SMALL_NUMBER)
				{
					return FMath::Lerp(Here, Pack.Trail[Point], Back / Gap);
				}

				Back -= Gap;
				Here = Pack.Trail[Point];
			}

			return Here;
		};

		const float Back = Place * RatGap + 13.0f * FMath::Frac(0.61f * Place);
		const FVector Heading = At(Back) - At(Back + NoseToTail);

		if (Heading.IsNearlyZero())
		{
			Bodies[Index]->SetWorldLocation(At(Back));
			continue;
		}

		const FVector Side = FVector(-Heading.Y, Heading.X, 0.0f).GetSafeNormal() * Stray * FMath::Sin(2.4f * Place);
		Bodies[Index]->SetWorldLocationAndRotation(At(Back) + Side, FRotator(0.0f, Heading.Rotation().Yaw, 0.0f));
	}
}

void ADungeonRats::ShowLabels(const TArray<FDungeonLocation>& Locations)
{
	TArray<FDungeonChewedItem> Broken;

	for (const FDungeonLocation& Location : Locations)
	{
		Broken.Append(Location.Chewed);
	}

	while (Labels.Num() > Broken.Num())
	{
		Labels.Pop()->DestroyComponent();
	}

	while (Labels.Num() < Broken.Num())
	{
		UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this);
		Label->SetupAttachment(RootComponent);
		Label->SetWorldSize(48.0f);
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetTextRenderColor(FColor(255, 150, 60));
		Label->RegisterComponent();
		Labels.Add(Label);
	}

	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const FRotator View = Camera != nullptr ? Camera->GetCameraRotation() : FRotator::ZeroRotator;

	for (int32 Index = 0; Index < Broken.Num(); ++Index)
	{
		const int32 Percent = FMath::Clamp(FMath::FloorToInt32(100.0f * Broken[Index].Repaired / DungeonMapSettings::RepairSeconds), 0, 99);

		Labels[Index]->SetText(FText::FromString(Broken[Index].bWorked
			? FString::Printf(TEXT("Mending %d%%"), Percent)
			: FString(TEXT("CHEWED - needs a worker"))));
		Labels[Index]->SetWorldLocationAndRotation(
			CellToWorld(Broken[Index].Cell) + FVector(0.0f, 0.0f, DungeonRatsPrivate::LabelHeight),
			FRotator(-View.Pitch, View.Yaw + 180.0f, 0.0f)
		);
	}
}

void ADungeonRats::Tell(const FString& Alert, const FString& Advice)
{
	LastAlert = Alert;
	LastAdvice = Advice;
}

int32 ADungeonRats::Apart(const int32 A, const int32 B) const
{
	return FMath::Max(FMath::Abs(A % GridSide - B % GridSide), FMath::Abs(A / GridSide - B / GridSide));
}

int32 ADungeonRats::WorldToCell(const FVector& Where) const
{
	const int32 X = FMath::FloorToInt32((Where.X - GridCenter.X) / CellSize + 0.5f * GridSide);
	const int32 Y = FMath::FloorToInt32((Where.Y - GridCenter.Y) / CellSize + 0.5f * GridSide);

	return X >= 0 && Y >= 0 && X < GridSide && Y < GridSide ? Y * GridSide + X : INDEX_NONE;
}

FVector ADungeonRats::CellToWorld(const int32 Cell) const
{
	const float Middle = 0.5f * (GridSide - 1);
	return GridCenter + FVector((Cell % GridSide - Middle) * CellSize, (Cell / GridSide - Middle) * CellSize, 0.0f);
}
