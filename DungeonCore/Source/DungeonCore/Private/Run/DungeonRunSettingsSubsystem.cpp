// Copyright Epic Games, Inc. All Rights Reserved.

#include "Run/DungeonRunSettingsSubsystem.h"

#include "DungeonCore.h"
#include "Misc/Guid.h"
#include "Subsystems/SubsystemCollection.h"
#include "Templates/TypeHash.h"
#include "UObject/Class.h"

namespace DungeonRunSettingsPrivate
{
	/** Enumerator name without the enum prefix, so logs read like the New Game card. */
	FString MapSizeName(const EDungeonMapSize Size)
	{
		const UEnum* Enum = StaticEnum<EDungeonMapSize>();
		return Enum != nullptr ? Enum->GetNameStringByValue(static_cast<int64>(Size)) : FString(TEXT("Unknown"));
	}
}

void UDungeonRunSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UE_LOG(LogDungeonCore, Log, TEXT("Run settings ready; MapSize=%s (%d) side=%d"),
		*DungeonRunSettingsPrivate::MapSizeName(MapSize),
		GetMapSizeIndex(),
		GetGridSide());
}

void UDungeonRunSettingsSubsystem::SetMapSize(const EDungeonMapSize InMapSize)
{
	if (MapSize == InMapSize)
	{
		return;
	}

	MapSize = InMapSize;

	UE_LOG(LogDungeonCore, Log, TEXT("MapSize set to %s (index %d, envelope %dx%d blocks)"),
		*DungeonRunSettingsPrivate::MapSizeName(MapSize),
		GetMapSizeIndex(),
		GetGridSide(), GetGridSide());

	OnRunSettingsChanged.Broadcast();
}

void UDungeonRunSettingsSubsystem::SetMapSizeFromIndex(const int32 InIndex)
{
	if (InIndex < 0 || InIndex >= DungeonRunSettings::MapSizeCount)
	{
		UE_LOG(LogDungeonCore, Warning, TEXT("MapSize index %d is out of range 0..%d; using Medium"),
			InIndex, DungeonRunSettings::MapSizeCount - 1);
		SetMapSize(EDungeonMapSize::Medium);
		return;
	}

	SetMapSize(static_cast<EDungeonMapSize>(InIndex));
}

int32 UDungeonRunSettingsSubsystem::GetRunSeed() const
{
	if (!bHasRunSeed)
	{
		UE_LOG(LogDungeonCore, Error,
			TEXT("GetRunSeed called before a seed was rolled or restored; the caller will generate a layout that no save slot describes"));
	}

	return RunSeed;
}

int32 UDungeonRunSettingsSubsystem::RollRunSeed()
{
	// A GUID rather than FMath::Rand so two runs started in the same second cannot collide.
	const FGuid Guid = FGuid::NewGuid();
	const uint32 Mixed = HashCombine(HashCombine(Guid.A, Guid.B), HashCombine(Guid.C, Guid.D));

	// Masked to non-negative: the seed is logged, quoted in bug reports, and fed to FRandomStream.
	RunSeed = static_cast<int32>(Mixed & 0x7FFFFFFFu);
	bHasRunSeed = true;

	UE_LOG(LogDungeonCore, Log, TEXT("RunSeed rolled: %d"), RunSeed);

	OnRunSettingsChanged.Broadcast();

	return RunSeed;
}

void UDungeonRunSettingsSubsystem::SetRunSeed(const int32 InRunSeed)
{
	if (bHasRunSeed && RunSeed == InRunSeed)
	{
		return;
	}

	RunSeed = InRunSeed;
	bHasRunSeed = true;

	UE_LOG(LogDungeonCore, Log, TEXT("RunSeed restored: %d"), RunSeed);

	OnRunSettingsChanged.Broadcast();
}

