// Copyright Epic Games, Inc. All Rights Reserved.

#include "Denizen/DungeonSneaker.h"

#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "DungeonCore.h"
#include "Engine/SkeletalMesh.h"

namespace DungeonSneakerPrivate
{
	/** Longest slice simulated at once, so a slow frame can't carry him past someone unnoticed. */
	constexpr float MaxStep = 0.1f;

	/** Attack start to the blow landing, and how long he stays in sight afterward. */
	constexpr float StrikeSeconds = 0.8f;
	constexpr float ShowAfterStrike = 3.0f;

	constexpr float ShowWhenSpotted = 4.0f;
	constexpr float ShowWhenGlimpsed = 0.35f;

	/** MonsterIdx is family * 4 + tier: 0 worker, 1 minion, 2 elite, 3 boss. */
	bool IsPrey(const int32 MonsterIndex)
	{
		return MonsterIndex % 4 <= 1;
	}
}

ADungeonSneaker::ADungeonSneaker()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetVisibility(false);
}

void ADungeonSneaker::SetBody(
	USkeletalMesh* Mesh,
	UAnimSequence* Idle,
	UAnimSequence* Walk,
	UAnimSequence* Attack,
	const float Scale,
	const float FacingYaw
)
{
	if (Mesh == nullptr || Idle == nullptr || Walk == nullptr || Attack == nullptr)
	{
		UE_LOG(LogDungeonCore, Error, TEXT("Sneaker is missing part of its body: mesh, idle, walk or attack"));
		return;
	}

	Body->SetSkeletalMeshAsset(Mesh);
	Body->SetRelativeRotation(FRotator(0.0f, FacingYaw, 0.0f));
	Body->SetRelativeScale3D(FVector(Scale));
	IdleAnim = Idle;
	WalkAnim = Walk;
	AttackAnim = Attack;
	Playing = nullptr;
	Play(IdleAnim, true);
}

void ADungeonSneaker::SetGrid(const int32 InGridSide, const float InCellSize, const FVector InGridCenter)
{
	GridSide = InGridSide;
	CellSize = InCellSize;
	GridCenter = InGridCenter;
}

void ADungeonSneaker::Wake(const int32 InHomeCell)
{
	FDungeonSneakerSave Save;
	Save.bActive = true;
	Save.HomeCell = InHomeCell;
	Save.Cell = InHomeCell;
	Save.RestLeft = FirstRestSeconds;
	Restore(Save);
}

void ADungeonSneaker::Restore(const FDungeonSneakerSave& Save)
{
	if (GridSide <= 0 || Save.HomeCell < 0 || Save.HomeCell >= GridSide * GridSide)
	{
		UE_LOG(LogDungeonCore, Error, TEXT("Sneaker can't live at cell %d of a %d grid"), Save.HomeCell, GridSide);
		return;
	}

	HomeCell = Save.HomeCell;
	Cell = Save.Cell >= 0 && Save.Cell < GridSide * GridSide ? Save.Cell : HomeCell;
	NextCell = INDEX_NONE;
	Walked = 0.0f;
	RestLeft = Save.RestLeft;
	ShowLeft = 0.0f;
	NearLast = 0;

	// A save made mid-chase resumes as a hunt; the strike itself is never saved.
	State = RestLeft > 0.0f ? EDungeonSneakerState::Resting : EDungeonSneakerState::Hunting;
	UpdateBody();
}

FDungeonSneakerSave ADungeonSneaker::GetSave() const
{
	FDungeonSneakerSave Save;
	Save.bActive = HomeCell != INDEX_NONE;
	Save.HomeCell = HomeCell;
	Save.Cell = Cell;
	Save.RestLeft = State == EDungeonSneakerState::Fleeing ? RestSeconds : RestLeft;
	return Save;
}

EDungeonSneakerEvent ADungeonSneaker::Advance(
	const float Seconds,
	const TArray<int32>& Cells,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx,
	int32& OutVictim
)
{
	OutVictim = INDEX_NONE;

	if (HomeCell == INDEX_NONE || Cells.Num() != GridSide * GridSide || MonsterCells.Num() != MonsterIdx.Num())
	{
		return EDungeonSneakerEvent::None;
	}

	EDungeonSneakerEvent Event = EDungeonSneakerEvent::None;

	for (float Left = Seconds; Left > 0.0f && Event == EDungeonSneakerEvent::None; Left -= DungeonSneakerPrivate::MaxStep)
	{
		Event = Step(FMath::Min(Left, DungeonSneakerPrivate::MaxStep), Cells, MonsterCells, MonsterIdx, OutVictim);
	}

	UpdateBody();
	return Event;
}

EDungeonSneakerEvent ADungeonSneaker::Step(
	const float Seconds,
	const TArray<int32>& Cells,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx,
	int32& OutVictim
)
{
	using namespace DungeonSneakerPrivate;

	ShowLeft = FMath::Max(0.0f, ShowLeft - Seconds);

	if (State == EDungeonSneakerState::Resting)
	{
		RestLeft -= Seconds;

		if (RestLeft <= 0.0f)
		{
			RestLeft = 0.0f;
			State = EDungeonSneakerState::Hunting;
		}

		return EDungeonSneakerEvent::None;
	}

	if (State == EDungeonSneakerState::Striking)
	{
		StrikeLeft -= Seconds;

		if (StrikeLeft > 0.0f)
		{
			return EDungeonSneakerEvent::None;
		}

		// Looked up again now: the prey may have walked off, or its index moved.
		OutVictim = FindVictim(MonsterCells, MonsterIdx);
		Flee(ShowAfterStrike);
		return OutVictim != INDEX_NONE ? EDungeonSneakerEvent::Killed : EDungeonSneakerEvent::None;
	}

	if (NextCell != INDEX_NONE)
	{
		Walked += Seconds / FMath::Max(0.05f, State == EDungeonSneakerState::Fleeing ? FleeSecondsPerSquare : SecondsPerSquare);

		if (Walked < 1.0f)
		{
			return EDungeonSneakerEvent::None;
		}

		Cell = NextCell;
		NextCell = INDEX_NONE;
		Walked = 0.0f;

		if (State == EDungeonSneakerState::Hunting)
		{
			int32 NearNow = 0;

			for (const int32 MonsterCell : MonsterCells)
			{
				NearNow += Distance(Cell, MonsterCell) <= NearSquares ? 1 : 0;
			}

			const int32 Rolls = NearNow - NearLast;
			NearLast = NearNow;

			for (int32 Roll = 0; Roll < Rolls; ++Roll)
			{
				if (FMath::FRand() < SpotChance)
				{
					Flee(ShowWhenSpotted);
					return EDungeonSneakerEvent::Spotted;
				}
			}

			if (FMath::FRand() < GlimpseChance)
			{
				ShowLeft = FMath::Max(ShowLeft, ShowWhenGlimpsed);
			}
		}
	}

	if (State == EDungeonSneakerState::Fleeing)
	{
		if (!StepToward(Cells, HomeCell))
		{
			State = EDungeonSneakerState::Resting;
			RestLeft = RestSeconds;
			NearLast = 0;
		}

		return EDungeonSneakerEvent::None;
	}

	const int32 Prey = FindLonePrey(Cells, MonsterCells, MonsterIdx);

	if (Prey == INDEX_NONE)
	{
		StepToward(Cells, HomeCell);
		return EDungeonSneakerEvent::None;
	}

	if (Distance(Cell, MonsterCells[Prey]) <= 1)
	{
		State = EDungeonSneakerState::Striking;
		StrikeLeft = StrikeSeconds;
		ShowLeft = StrikeSeconds + ShowAfterStrike;

		const FVector Toward = CellToWorld(MonsterCells[Prey]) - CellToWorld(Cell);

		if (!Toward.IsNearlyZero())
		{
			SetActorRotation(FRotator(0.0f, Toward.Rotation().Yaw, 0.0f));
		}

		return EDungeonSneakerEvent::None;
	}

	StepToward(Cells, MonsterCells[Prey]);
	return EDungeonSneakerEvent::None;
}

int32 ADungeonSneaker::Distance(const int32 A, const int32 B) const
{
	return FMath::Max(FMath::Abs(A % GridSide - B % GridSide), FMath::Abs(A / GridSide - B / GridSide));
}

TArray<int32> ADungeonSneaker::Flood(const TArray<int32>& Cells, const int32 Goal) const
{
	TArray<int32> Steps;
	Steps.Init(INDEX_NONE, Cells.Num());

	if (!Cells.IsValidIndex(Goal))
	{
		return Steps;
	}

	TArray<int32> Queue;
	Queue.Add(Goal);
	Steps[Goal] = 0;

	for (int32 Head = 0; Head < Queue.Num(); ++Head)
	{
		const int32 At = Queue[Head];
		const int32 X = At % GridSide;

		for (const int32 Move : { -1, 1, -GridSide, GridSide })
		{
			const int32 To = At + Move;
			const bool bWraps = (Move == -1 && X == 0) || (Move == 1 && X == GridSide - 1);

			if (!bWraps && Cells.IsValidIndex(To) && Cells[To] != 0 && Steps[To] == INDEX_NONE)
			{
				Steps[To] = Steps[At] + 1;
				Queue.Add(To);
			}
		}
	}

	return Steps;
}

int32 ADungeonSneaker::FindLonePrey(const TArray<int32>& Cells, const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx) const
{
	const TArray<int32> Steps = Flood(Cells, Cell);
	int32 Best = INDEX_NONE;

	for (int32 Index = 0; Index < MonsterCells.Num(); ++Index)
	{
		const int32 At = MonsterCells[Index];

		if (!DungeonSneakerPrivate::IsPrey(MonsterIdx[Index]) || !Steps.IsValidIndex(At) || Steps[At] == INDEX_NONE)
		{
			continue;
		}

		if (Best != INDEX_NONE && Steps[At] >= Steps[MonsterCells[Best]])
		{
			continue;
		}

		bool bAlone = true;

		for (int32 Other = 0; Other < MonsterCells.Num() && bAlone; ++Other)
		{
			bAlone = Other == Index || Distance(At, MonsterCells[Other]) > NearSquares;
		}

		if (bAlone)
		{
			Best = Index;
		}
	}

	return Best;
}

int32 ADungeonSneaker::FindVictim(const TArray<int32>& MonsterCells, const TArray<int32>& MonsterIdx) const
{
	int32 Best = INDEX_NONE;

	for (int32 Index = 0; Index < MonsterCells.Num(); ++Index)
	{
		const int32 Away = Distance(Cell, MonsterCells[Index]);

		if (DungeonSneakerPrivate::IsPrey(MonsterIdx[Index]) && Away <= 1
			&& (Best == INDEX_NONE || Away < Distance(Cell, MonsterCells[Best])))
		{
			Best = Index;
		}
	}

	return Best;
}

bool ADungeonSneaker::StepToward(const TArray<int32>& Cells, const int32 Goal)
{
	const TArray<int32> Steps = Flood(Cells, Goal);

	if (Cell == Goal || !Steps.IsValidIndex(Cell) || Steps[Cell] <= 0)
	{
		return false;
	}

	for (const int32 Move : { -1, 1, -GridSide, GridSide })
	{
		const int32 To = Cell + Move;

		// Steps can only be one lower across a real neighbour, so a wrapped edge never matches.
		if (Steps.IsValidIndex(To) && Steps[To] == Steps[Cell] - 1 && Distance(Cell, To) == 1)
		{
			NextCell = To;
			Walked = 0.0f;
			SetActorRotation(FRotator(0.0f, (CellToWorld(To) - CellToWorld(Cell)).Rotation().Yaw, 0.0f));
			return true;
		}
	}

	return false;
}

void ADungeonSneaker::Flee(const float ShowSeconds)
{
	State = EDungeonSneakerState::Fleeing;
	NextCell = INDEX_NONE;
	Walked = 0.0f;
	NearLast = 0;
	ShowLeft = ShowSeconds;
}

void ADungeonSneaker::Play(UAnimSequence* Sequence, const bool bLoop)
{
	if (Sequence != nullptr && Sequence != Playing)
	{
		Playing = Sequence;
		Body->PlayAnimation(Sequence, bLoop);
	}
}

void ADungeonSneaker::UpdateBody()
{
	const FVector From = CellToWorld(Cell);
	SetActorLocation(NextCell == INDEX_NONE ? From : FMath::Lerp(From, CellToWorld(NextCell), FMath::Clamp(Walked, 0.0f, 1.0f)));
	Body->SetVisibility(IsShown());

	if (State == EDungeonSneakerState::Striking)
	{
		Play(AttackAnim, false);
	}
	else
	{
		Play(NextCell != INDEX_NONE ? WalkAnim : IdleAnim, true);
	}
}

FVector ADungeonSneaker::CellToWorld(const int32 InCell) const
{
	const float Middle = 0.5f * (GridSide - 1);
	return GridCenter + FVector((InCell % GridSide - Middle) * CellSize, (InCell / GridSide - Middle) * CellSize, 0.0f);
}
