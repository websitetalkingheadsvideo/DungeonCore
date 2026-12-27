// Copyright Epic Games, Inc. All Rights Reserved.

#include "Map/DungeonMapLibrary.h"

#include "DungeonCore.h"
#include "Map/DungeonMapSettings.h"
#include "Math/RandomStream.h"
#include "Templates/TypeHash.h"

namespace DungeonMapPrivate
{
	/** Separates the hidden places from anything else later drawn from the run seed. */
	constexpr uint32 LocationSalt = 0x10CA7105u;

	/** The four ways out of the mountain, as the step from the inside square to the outside one. */
	const FIntPoint Sides[] = { FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0) };

	FIntRect ToRect(const FDungeonLocation& Location)
	{
		return FIntRect(Location.X, Location.Y, Location.X + Location.SizeX, Location.Y + Location.SizeY);
	}

	struct FMapView
	{
		const int32 Side;
		const TArray<bool>& Mountain;

		bool IsRockToDig(const int32 X, const int32 Y) const
		{
			return X > 0 && Y > 0 && X < Side - 1 && Y < Side - 1 && !Mountain[Y * Side + X];
		}

		bool IsAllRockToDig(const FIntRect& Rect) const
		{
			for (int32 Y = Rect.Min.Y; Y < Rect.Max.Y; ++Y)
			{
				for (int32 X = Rect.Min.X; X < Rect.Max.X; ++X)
				{
					if (!IsRockToDig(X, Y))
					{
						return false;
					}
				}
			}

			return true;
		}

		/** Distance on the longer axis from the core square to the nearest square of Rect. */
		int32 DistanceToCore(const FIntRect& Rect) const
		{
			const int32 Core = Side / 2;
			const int32 DistanceX = FMath::Max3(Rect.Min.X - Core, Core - (Rect.Max.X - 1), 0);
			const int32 DistanceY = FMath::Max3(Rect.Min.Y - Core, Core - (Rect.Max.Y - 1), 0);

			return FMath::Max(DistanceX, DistanceY);
		}
	};

	bool IsClearOfOthers(const FIntRect& Rect, const TArray<FDungeonLocation>& Placed)
	{
		FIntRect Padded = Rect;
		Padded.InflateRect(DungeonMapSettings::Padding);

		return !Placed.ContainsByPredicate([&Padded](const FDungeonLocation& Other)
		{
			return Padded.Intersect(ToRect(Other));
		});
	}

	/** Interior places keep Padding squares of rock from the edge too, so finding one never opens the mountain. */
	void FindInteriorSpots(const FMapView& Map, const FIntPoint Size, const TArray<FDungeonLocation>& Placed, TArray<FIntRect>& OutSpots)
	{
		for (int32 Y = 1; Y + Size.Y < Map.Side; ++Y)
		{
			for (int32 X = 1; X + Size.X < Map.Side; ++X)
			{
				const FIntRect Rect(X, Y, X + Size.X, Y + Size.Y);
				FIntRect Padded = Rect;
				Padded.InflateRect(DungeonMapSettings::Padding);

				if (Map.DistanceToCore(Rect) >= DungeonMapSettings::MinInteriorDistance
					&& Map.IsAllRockToDig(Padded)
					&& IsClearOfOthers(Rect, Placed))
				{
					OutSpots.Add(Rect);
				}
			}
		}
	}

	/**
	 * Spots on one side of the mountain where only the outermost square meets the edge, so finding
	 * the place opens exactly one way in.
	 */
	void FindEntranceSpots(
		const FMapView& Map,
		const FIntPoint Outward,
		const FDungeonLocationDefinition& Definition,
		const TArray<FDungeonLocation>& Placed,
		TArray<FIntRect>& OutSpots
	)
	{
		const FIntPoint Along(FMath::Abs(Outward.Y), FMath::Abs(Outward.X));

		for (int32 Cell = 0; Cell < Map.Mountain.Num(); ++Cell)
		{
			const FIntPoint Outer(Cell % Map.Side, Cell / Map.Side);
			const FIntPoint Inner = Outer - Outward * (Definition.SizeInward - 1);
			const FIntRect Rect(Outer.ComponentMin(Inner), Outer.ComponentMax(Inner) + FIntPoint(1, 1));

			if (!Map.IsAllRockToDig(Rect) || Map.IsRockToDig(Outer.X + Outward.X, Outer.Y + Outward.Y))
			{
				continue;
			}

			// The edge must run straight past the outer square, or a corner would open a second way in.
			const bool bFlatEdge = Map.IsRockToDig(Outer.X + Along.X, Outer.Y + Along.Y)
				&& Map.IsRockToDig(Outer.X - Along.X, Outer.Y - Along.Y);

			if (bFlatEdge
				&& Map.DistanceToCore(FIntRect(Outer, Outer + FIntPoint(1, 1))) >= DungeonMapSettings::MinEntranceDistance
				&& IsClearOfOthers(Rect, Placed))
			{
				OutSpots.Add(Rect);
			}
		}
	}

	template <typename ElementType>
	void Shuffle(TArray<ElementType>& Items, FRandomStream& Stream)
	{
		for (int32 Index = Items.Num() - 1; Index > 0; --Index)
		{
			Items.Swap(Index, Stream.RandRange(0, Index));
		}
	}

	void Place(const FDungeonLocationDefinition& Definition, const TArray<FIntRect>& Spots, FRandomStream& Stream, TArray<FDungeonLocation>& Placed)
	{
		const FIntRect& Rect = Spots[Stream.RandRange(0, Spots.Num() - 1)];

		FDungeonLocation& Location = Placed.AddDefaulted_GetRef();
		Location.Type = Definition.Type;
		Location.Name = Definition.Name;
		Location.X = Rect.Min.X;
		Location.Y = Rect.Min.Y;
		Location.SizeX = Rect.Width();
		Location.SizeY = Rect.Height();
	}

	void PlaceEntrances(const FMapView& Map, const int32 Count, FRandomStream& Stream, TArray<FDungeonLocation>& Placed)
	{
		TArray<const FDungeonLocationDefinition*> Definitions;
		for (const FDungeonLocationDefinition& Definition : DungeonMapSettings::Catalog)
		{
			if (Definition.bEntrance)
			{
				Definitions.Add(&Definition);
			}
		}

		TArray<FIntPoint> Outwards(Sides, UE_ARRAY_COUNT(Sides));
		Shuffle(Outwards, Stream);

		// One per side, so two entrances never share one.
		for (const FIntPoint& Outward : Outwards)
		{
			if (Placed.Num() == Count)
			{
				return;
			}

			const FDungeonLocationDefinition& Definition = *Definitions[Stream.RandRange(0, Definitions.Num() - 1)];
			TArray<FIntRect> Spots;
			FindEntranceSpots(Map, Outward, Definition, Placed, Spots);

			if (Spots.Num() > 0)
			{
				Place(Definition, Spots, Stream, Placed);
			}
		}
	}

	void PlaceInteriors(const FMapView& Map, const int32 Count, FRandomStream& Stream, TArray<FDungeonLocation>& Placed)
	{
		TArray<const FDungeonLocationDefinition*> Shuffled;
		for (const FDungeonLocationDefinition& Definition : DungeonMapSettings::Catalog)
		{
			if (!Definition.bEntrance)
			{
				Shuffled.Add(&Definition);
			}
		}

		Shuffle(Shuffled, Stream);

		// Places the player can't tell apart by name (the two lakes) only share a run when nothing else is left.
		TArray<const FDungeonLocationDefinition*> Definitions;
		TArray<const FDungeonLocationDefinition*> Repeats;
		for (const FDungeonLocationDefinition* Definition : Shuffled)
		{
			const bool bRepeat = Definitions.ContainsByPredicate([Definition](const FDungeonLocationDefinition* Other)
			{
				return FCString::Strcmp(Other->Name, Definition->Name) == 0;
			});

			(bRepeat ? Repeats : Definitions).Add(Definition);
		}

		Definitions.Append(Repeats);

		for (const FDungeonLocationDefinition* Definition : Definitions)
		{
			if (Placed.Num() == Count)
			{
				return;
			}

			FIntPoint Size(Definition->SizeAlong, Definition->SizeInward);
			if (Stream.RandRange(0, 1) == 1)
			{
				Swap(Size.X, Size.Y);
			}

			TArray<FIntRect> Spots;
			FindInteriorSpots(Map, Size, Placed, Spots);

			if (Spots.Num() > 0)
			{
				Place(*Definition, Spots, Stream, Placed);
			}
		}
	}
}

TArray<FDungeonLocation> UDungeonMapLibrary::GenerateLocations(
	const int32 RunSeed,
	const EDungeonMapSize MapSize,
	const int32 GridSide,
	const TArray<bool>& Mountain
)
{
	TArray<FDungeonLocation> Placed;

	if (GridSide <= 0 || Mountain.Num() != GridSide * GridSide)
	{
		UE_LOG(LogDungeonCore, Error, TEXT("Hidden places not generated: mountain has %d squares, expected a %dx%d grid"),
			Mountain.Num(), GridSide, GridSide);

		return Placed;
	}

	const DungeonMapPrivate::FMapView Map{ GridSide, Mountain };
	FRandomStream Stream(static_cast<int32>(HashCombine(static_cast<uint32>(RunSeed), DungeonMapPrivate::LocationSalt)));

	const int32 Wanted = DungeonMapSettings::GetLocationCount(MapSize);

	DungeonMapPrivate::PlaceEntrances(Map, DungeonMapSettings::GetEntranceCount(MapSize), Stream, Placed);
	DungeonMapPrivate::PlaceInteriors(Map, Wanted, Stream, Placed);

	if (Placed.Num() < Wanted)
	{
		UE_LOG(LogDungeonCore, Error, TEXT("Only %d of %d hidden places fit (seed %d, side %d)"),
			Placed.Num(), Wanted, RunSeed, GridSide);
	}

	return Placed;
}

TArray<FDungeonLocation> UDungeonMapLibrary::OpenTouchedLocations(
	TArray<FDungeonLocation>& Locations,
	TArray<int32>& Cells,
	const int32 GridSide
)
{
	TArray<FDungeonLocation> Found;

	if (GridSide <= 0 || Cells.Num() != GridSide * GridSide)
	{
		return Found;
	}

	const auto IsOpen = [&Cells, GridSide](const int32 X, const int32 Y)
	{
		return X >= 0 && Y >= 0 && X < GridSide && Y < GridSide && Cells[Y * GridSide + X] != 0;
	};

	for (FDungeonLocation& Location : Locations)
	{
		if (Location.bRevealed)
		{
			continue;
		}

		const TArray<int32> Footprint = GetLocationCells(Location, GridSide);

		// Diagonal contact does not count: nothing can walk through a corner.
		const bool bTouched = Footprint.ContainsByPredicate([&IsOpen, GridSide](const int32 Cell)
		{
			const int32 X = Cell % GridSide;
			const int32 Y = Cell / GridSide;

			return IsOpen(X, Y) || IsOpen(X - 1, Y) || IsOpen(X + 1, Y) || IsOpen(X, Y - 1) || IsOpen(X, Y + 1);
		});

		if (!bTouched)
		{
			continue;
		}

		for (const int32 Cell : Footprint)
		{
			Cells[Cell] = 1;
		}

		Location.bRevealed = true;
		Found.Add(Location);

		UE_LOG(LogDungeonCore, Log, TEXT("Hidden place found: %s at %d %d (%dx%d)"),
			*Location.Name, Location.X, Location.Y, Location.SizeX, Location.SizeY);
	}

	return Found;
}

TArray<int32> UDungeonMapLibrary::GetLocationCells(const FDungeonLocation& Location, const int32 GridSide)
{
	TArray<int32> Cells;

	for (int32 Y = FMath::Max(Location.Y, 0); Y < FMath::Min(Location.Y + Location.SizeY, GridSide); ++Y)
	{
		for (int32 X = FMath::Max(Location.X, 0); X < FMath::Min(Location.X + Location.SizeX, GridSide); ++X)
		{
			Cells.Add(Y * GridSide + X);
		}
	}

	return Cells;
}

namespace DungeonMapPrivate
{
	int32 MaxWorkers(const EDungeonLocationType Type)
	{
		switch (Type)
		{
		case EDungeonLocationType::VeinOfOre:
			return DungeonMapSettings::MaxVeinWorkers;
		case EDungeonLocationType::BanditCamp:
			return DungeonMapSettings::MaxCampWorkers;
		default:
			return DungeonMapSettings::MaxLakeWorkers;
		}
	}

	float WorkSeconds(const EDungeonLocationType Type)
	{
		return Type == EDungeonLocationType::BanditCamp ? DungeonMapSettings::CampWorkSeconds : DungeonMapSettings::LakeWorkSeconds;
	}

	int32 CountWorkers(const FDungeonLocation& Location, const TArray<int32>& WorkerCells, const int32 GridSide)
	{
		const TArray<int32> Footprint = UDungeonMapLibrary::GetLocationCells(Location, GridSide);
		int32 Count = 0;

		for (const int32 Cell : WorkerCells)
		{
			Count += Footprint.Contains(Cell) ? 1 : 0;
		}

		return FMath::Min(Count, MaxWorkers(Location.Type));
	}
}

bool UDungeonMapLibrary::NeedsClearing(const FDungeonLocation& Location)
{
	if (Location.bCleared)
	{
		return false;
	}

	switch (Location.Type)
	{
	case EDungeonLocationType::UndergroundLake:
	case EDungeonLocationType::UndergroundLakeIsland:
	case EDungeonLocationType::BanditCamp:
	case EDungeonLocationType::InfestedCave:
	case EDungeonLocationType::DarkCathedral:
	case EDungeonLocationType::RatNest:
		return true;
	default:
		return false;
	}
}

bool UDungeonMapLibrary::CanWorkersClear(const FDungeonLocation& Location)
{
	const bool bHasWork = Location.Type == EDungeonLocationType::UndergroundLake
		|| Location.Type == EDungeonLocationType::UndergroundLakeIsland
		|| Location.Type == EDungeonLocationType::InfestedCave
		|| Location.Type == EDungeonLocationType::DarkCathedral
		|| Location.Type == EDungeonLocationType::BanditCamp
		|| Location.Type == EDungeonLocationType::RatNest;

	return bHasWork && Location.bRevealed && !Location.bCleared;
}

int32 UDungeonMapLibrary::GetMaxWorkers(const FDungeonLocation& Location)
{
	return DungeonMapPrivate::MaxWorkers(Location.Type);
}

bool UDungeonMapLibrary::IsChewed(const TArray<FDungeonLocation>& Locations, const int32 Cell)
{
	return Locations.ContainsByPredicate([Cell](const FDungeonLocation& Location)
	{
		return Location.Chewed.ContainsByPredicate([Cell](const FDungeonChewedItem& Chewed) { return Chewed.Cell == Cell; });
	});
}

bool UDungeonMapLibrary::IsWorkCell(const TArray<FDungeonLocation>& Locations, const int32 Cell, const int32 GridSide)
{
	return Locations.ContainsByPredicate([Cell, GridSide](const FDungeonLocation& Location)
	{
		const bool bMending = GridSide > 0 && Location.Chewed.ContainsByPredicate([Cell, GridSide](const FDungeonChewedItem& Chewed)
		{
			return FMath::Abs(Chewed.Cell % GridSide - Cell % GridSide) <= 1 && FMath::Abs(Chewed.Cell / GridSide - Cell / GridSide) <= 1;
		});

		return bMending || ((CanWorkersClear(Location) || CanWorkersMine(Location)) && GetLocationCells(Location, GridSide).Contains(Cell));
	});
}

FString UDungeonMapLibrary::GetClearingText(const FDungeonLocation& Location, const TArray<int32>& WorkerCells, const int32 GridSide)
{
	const int32 Workers = DungeonMapPrivate::CountWorkers(Location, WorkerCells, GridSide);
	const int32 Most = DungeonMapPrivate::MaxWorkers(Location.Type);

	if (CanWorkersMine(Location))
	{
		return Workers > 0
			? FString::Printf(TEXT("Mining +%g mana/sec  (%d of %d workers)"), Workers * DungeonMapSettings::VeinManaPerWorker, Workers, Most)
			: FString::Printf(TEXT("Send up to %d workers to mine"), Most);
	}

	const int32 Percent = FMath::Clamp(FMath::FloorToInt32(100.0f * Location.WorkDone / DungeonMapPrivate::WorkSeconds(Location.Type)), 0, 99);

	if (Location.Type == EDungeonLocationType::BanditCamp)
	{
		if (Workers > 0)
		{
			return FString::Printf(TEXT("Looting %d%%"), Percent);
		}

		return Percent > 0
			? FString::Printf(TEXT("%d%% looted - needs a worker"), Percent)
			: FString(TEXT("Send a worker to loot"));
	}

	if (Location.Type == EDungeonLocationType::DarkCathedral)
	{
		const TCHAR* Haunted = IsHaunted(Location) ? TEXT("HAUNTED  -  ") : TEXT("");

		if (Workers > 0)
		{
			return FString::Printf(TEXT("%sCleansing %d%%  (%d of %d workers)"), Haunted, Percent, Workers, Most);
		}

		return Percent > 0
			? FString::Printf(TEXT("%s%d%% cleansed - needs workers"), Haunted, Percent)
			: FString::Printf(TEXT("%sSend up to %d workers to cleanse"), Haunted, Most);
	}

	const bool bNeedsGuard = Location.Type == EDungeonLocationType::InfestedCave && !Location.bGuarded;

	if (Workers > 0)
	{
		return FString::Printf(TEXT("Clearing %d%%  (%d of %d workers)%s"), Percent, Workers, Most, bNeedsGuard ? TEXT("  -  NO GUARD") : TEXT(""));
	}

	if (bNeedsGuard && Percent == 0)
	{
		return FString::Printf(TEXT("Send up to %d workers and a guard to clear"), Most);
	}

	return Percent > 0
		? FString::Printf(TEXT("%d%% cleared - needs workers"), Percent)
		: FString::Printf(TEXT("Send up to %d workers to clear"), Most);
}

int32 UDungeonMapLibrary::AdvanceHatching(
	TArray<FDungeonLocation>& Locations,
	const TArray<int32>& WorkerCells,
	const TArray<int32>& MonsterCells,
	const TArray<int32>& MonsterIdx,
	const int32 GridSide,
	const float Seconds
)
{
	int32 Killed = INDEX_NONE;

	if (GridSide <= 0 || Seconds <= 0.0f || MonsterCells.Num() != MonsterIdx.Num())
	{
		return Killed;
	}

	for (FDungeonLocation& Location : Locations)
	{
		if (Location.Type != EDungeonLocationType::InfestedCave || !CanWorkersClear(Location))
		{
			continue;
		}

		const TArray<int32> Footprint = GetLocationCells(Location, GridSide);
		int32 Worker = INDEX_NONE;
		Location.bGuarded = false;

		for (int32 Index = 0; Index < MonsterCells.Num(); ++Index)
		{
			if (!Footprint.Contains(MonsterCells[Index]))
			{
				continue;
			}

			// Four tiers to a family; the first is the worker, anything above it can stand guard.
			if (MonsterIdx[Index] % 4 != 0)
			{
				Location.bGuarded = true;
			}
			else if (Worker == INDEX_NONE)
			{
				Worker = Index;
			}
		}

		// The eggs only stir while the cave is being worked. A guard holds the clock, it does not wind it back.
		if (Location.bGuarded || Worker == INDEX_NONE || DungeonMapPrivate::CountWorkers(Location, WorkerCells, GridSide) == 0)
		{
			continue;
		}

		Location.HatchTime += Seconds;

		if (Location.HatchTime >= DungeonMapSettings::HatchSeconds && Killed == INDEX_NONE)
		{
			Location.HatchTime = 0.0f;
			Killed = Worker;
			UE_LOG(LogDungeonCore, Log, TEXT("An egg hatched in %s at %d,%d"), *Location.Name, Location.X, Location.Y);
		}
	}

	return Killed;
}

TArray<FDungeonLocation> UDungeonMapLibrary::AdvanceHaunting(TArray<FDungeonLocation>& Locations, const float Seconds)
{
	TArray<FDungeonLocation> Woken;

	for (FDungeonLocation& Location : Locations)
	{
		const bool bAsleep = Location.Type == EDungeonLocationType::DarkCathedral && CanWorkersClear(Location) && !IsHaunted(Location);

		if (!bAsleep || Seconds <= 0.0f)
		{
			continue;
		}

		Location.HauntTime += Seconds;

		if (IsHaunted(Location))
		{
			Woken.Add(Location);
			UE_LOG(LogDungeonCore, Log, TEXT("Ghosts woke in %s at %d,%d"), *Location.Name, Location.X, Location.Y);
		}
	}

	return Woken;
}

bool UDungeonMapLibrary::IsHaunted(const FDungeonLocation& Location)
{
	return Location.Type == EDungeonLocationType::DarkCathedral
		&& Location.bRevealed
		&& !Location.bCleared
		&& Location.HauntTime >= DungeonMapSettings::HauntSeconds;
}

bool UDungeonMapLibrary::ShowsScenery(const FDungeonLocation& Location)
{
	return Location.bRevealed && (!Location.bCleared || Location.Type == EDungeonLocationType::DarkCathedral);
}

TArray<FVector> UDungeonMapLibrary::GetFogHints(const TArray<FDungeonLocation>& Locations, const TArray<bool>& Revealed, const int32 GridSide)
{
	TArray<FVector> Hints;

	if (GridSide <= 0 || Revealed.Num() != GridSide * GridSide)
	{
		return Hints;
	}

	for (const FDungeonLocation& Location : Locations)
	{
		if (Location.bRevealed)
		{
			continue;
		}

		float Nearest = DungeonMapSettings::HintRange + 1.0f;
		FVector Hint = FVector::ZeroVector;

		for (int32 Cell = 0; Cell < Revealed.Num(); ++Cell)
		{
			if (!Revealed[Cell])
			{
				continue;
			}

			const FVector2D Clear(Cell % GridSide, Cell / GridSide);
			const FVector2D Edge(
				FMath::Clamp<double>(Clear.X, Location.X, Location.X + Location.SizeX - 1),
				FMath::Clamp<double>(Clear.Y, Location.Y, Location.Y + Location.SizeY - 1)
			);
			const float Distance = FVector2D::Distance(Clear, Edge);

			if (Distance >= Nearest)
			{
				continue;
			}

			// One square out from the place, toward the clear ground, so the hint never sits on the place itself.
			const FVector2D Beside = Edge + (Clear - Edge).GetSafeNormal();
			const float Closeness = 1.0f - (Distance - 1.0f) / DungeonMapSettings::HintRange;
			Nearest = Distance;
			Hint = FVector(
				FMath::RoundToDouble(Beside.X),
				FMath::RoundToDouble(Beside.Y),
				FMath::Lerp(DungeonMapSettings::FaintestHint, 1.0f, FMath::Clamp(Closeness, 0.0f, 1.0f))
			);
		}

		if (Nearest > DungeonMapSettings::HintRange)
		{
			continue;
		}

		// Clear ground has reached the place: move the hint to the closest fog still standing beside it.
		const int32 HintCell = FMath::RoundToInt32(Hint.Y) * GridSide + FMath::RoundToInt32(Hint.X);

		if (Revealed.IsValidIndex(HintCell) && Revealed[HintCell])
		{
			const FVector2D From(Hint.X, Hint.Y);
			double Closest = TNumericLimits<double>::Max();

			for (int32 Y = FMath::Max(0, Location.Y - 2); Y < FMath::Min(GridSide, Location.Y + Location.SizeY + 2); ++Y)
			{
				for (int32 X = FMath::Max(0, Location.X - 2); X < FMath::Min(GridSide, Location.X + Location.SizeX + 2); ++X)
				{
					const bool bInside = X >= Location.X && X < Location.X + Location.SizeX && Y >= Location.Y && Y < Location.Y + Location.SizeY;
					const double Distance = FVector2D::Distance(From, FVector2D(X, Y));

					if (!bInside && !Revealed[Y * GridSide + X] && Distance < Closest)
					{
						Closest = Distance;
						Hint.X = X;
						Hint.Y = Y;
					}
				}
			}
		}

		Hints.Add(Hint);
	}

	return Hints;
}

bool UDungeonMapLibrary::CanWorkersMine(const FDungeonLocation& Location)
{
	return Location.Type == EDungeonLocationType::VeinOfOre && Location.bRevealed;
}

float UDungeonMapLibrary::GetVeinIncome(const TArray<FDungeonLocation>& Locations, const TArray<int32>& WorkerCells, const int32 GridSide)
{
	int32 Miners = 0;

	for (const FDungeonLocation& Location : Locations)
	{
		Miners += CanWorkersMine(Location) ? DungeonMapPrivate::CountWorkers(Location, WorkerCells, GridSide) : 0;
	}

	return Miners * DungeonMapSettings::VeinManaPerWorker;
}

int32 UDungeonMapLibrary::GetWorkerLimitBonus(const TArray<FDungeonLocation>& Locations)
{
	int32 Veins = 0;

	for (const FDungeonLocation& Location : Locations)
	{
		Veins += CanWorkersMine(Location) ? 1 : 0;
	}

	return Veins * DungeonMapSettings::VeinWorkerLimitBonus;
}

TArray<FDungeonLocation> UDungeonMapLibrary::AdvanceClearing(
	TArray<FDungeonLocation>& Locations,
	const TArray<int32>& WorkerCells,
	const int32 GridSide,
	const float Seconds
)
{
	TArray<FDungeonLocation> Finished;

	if (GridSide <= 0 || Seconds <= 0.0f || WorkerCells.IsEmpty())
	{
		return Finished;
	}

	for (FDungeonLocation& Location : Locations)
	{
		if (!CanWorkersClear(Location))
		{
			continue;
		}

		Location.WorkDone += Seconds * DungeonMapPrivate::CountWorkers(Location, WorkerCells, GridSide);

		if (Location.WorkDone >= DungeonMapPrivate::WorkSeconds(Location.Type))
		{
			Location.bCleared = true;
			Finished.Add(Location);
			UE_LOG(LogDungeonCore, Log, TEXT("%s at %d,%d cleared"), *Location.Name, Location.X, Location.Y);
		}
	}

	return Finished;
}
