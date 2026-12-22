// Copyright Epic Games, Inc. All Rights Reserved.

#include "Run/DungeonDifficultySubsystem.h"

#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Subsystems/SubsystemCollection.h"
#include "UObject/Class.h"

DEFINE_LOG_CATEGORY(LogDungeonDifficulty);

const FString UDungeonDifficultySubsystem::OutcomeTablePath = TEXT("/Game/Data/DT_DifficultyOutcomes.DT_DifficultyOutcomes");
const FName UDungeonDifficultySubsystem::WorkerJobInterruptKey(TEXT("WorkerJobInterrupt"));

namespace DungeonDifficultyPrivate
{
	/** Enumerator name without the enum prefix, e.g. "IronLey", so logs read like the design doc. */
	FString TierName(const EDungeonRunDifficulty Tier)
	{
		const UEnum* Enum = StaticEnum<EDungeonRunDifficulty>();
		return Enum != nullptr ? Enum->GetNameStringByValue(static_cast<int64>(Tier)) : FString(TEXT("Unknown"));
	}

	const TArray<EDungeonRunDifficulty>& AllTiers()
	{
		static const TArray<EDungeonRunDifficulty> Tiers = {
			EDungeonRunDifficulty::Sanctuary,
			EDungeonRunDifficulty::Standard,
			EDungeonRunDifficulty::IronLey
		};
		return Tiers;
	}
}

void UDungeonDifficultySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadOutcomeTable();
	UE_LOG(LogDungeonDifficulty, Log, TEXT("Difficulty subsystem ready; run tier defaults to %s"),
		*DungeonDifficultyPrivate::TierName(Difficulty));
}

void UDungeonDifficultySubsystem::SetDifficulty(const EDungeonRunDifficulty InDifficulty)
{
	if (Difficulty == InDifficulty)
	{
		return;
	}

	Difficulty = InDifficulty;
	UE_LOG(LogDungeonDifficulty, Log, TEXT("Difficulty set to %s (index %d)"),
		*DungeonDifficultyPrivate::TierName(Difficulty), GetDifficultyIndex());

	OnDifficultyChanged.Broadcast(Difficulty);
}

void UDungeonDifficultySubsystem::SetDifficultyFromIndex(const int32 InIndex)
{
	if (InIndex < 0 || InIndex > 2)
	{
		UE_LOG(LogDungeonDifficulty, Warning, TEXT("Difficulty index %d is out of range 0..2; using Standard"), InIndex);
		SetDifficulty(EDungeonRunDifficulty::Standard);
		return;
	}

	SetDifficulty(static_cast<EDungeonRunDifficulty>(InIndex));
}

void UDungeonDifficultySubsystem::LoadOutcomeTable()
{
	if (CachedOutcomeTable != nullptr)
	{
		return;
	}

	CachedOutcomeTable = LoadObject<UDataTable>(nullptr, *OutcomeTablePath);
	if (CachedOutcomeTable == nullptr)
	{
		UE_LOG(LogDungeonDifficulty, Warning, TEXT("Difficulty outcome table missing at %s; every outcome lookup will fail"),
			*OutcomeTablePath);
		return;
	}

	if (CachedOutcomeTable->GetRowStruct() != FDifficultyOutcomeRow::StaticStruct())
	{
		UE_LOG(LogDungeonDifficulty, Error, TEXT("%s does not use DifficultyOutcomeRow as its row struct"),
			*OutcomeTablePath);
	}

	UE_LOG(LogDungeonDifficulty, Log, TEXT("Loaded %d difficulty outcome row(s) from %s"),
		CachedOutcomeTable->GetRowMap().Num(), *OutcomeTablePath);
}

const FDifficultyOutcomeRow* UDungeonDifficultySubsystem::FindOutcomeRow(const FName OutcomeKey)
{
	LoadOutcomeTable();
	if (CachedOutcomeTable == nullptr)
	{
		return nullptr;
	}

	return CachedOutcomeTable->FindRow<FDifficultyOutcomeRow>(OutcomeKey, TEXT("DungeonDifficulty"), /*bWarnIfRowMissing*/ false);
}

UDataTable* UDungeonDifficultySubsystem::GetOutcomeTable()
{
	LoadOutcomeTable();
	return CachedOutcomeTable;
}

bool UDungeonDifficultySubsystem::GetOutcomeValue(const FName OutcomeKey, double& OutValue)
{
	return GetOutcomeValueForTier(OutcomeKey, Difficulty, OutValue);
}

bool UDungeonDifficultySubsystem::GetOutcomeValueForTier(const FName OutcomeKey, const EDungeonRunDifficulty Tier, double& OutValue)
{
	const FDifficultyOutcomeRow* Row = FindOutcomeRow(OutcomeKey);
	if (Row == nullptr)
	{
		UE_LOG(LogDungeonDifficulty, Warning, TEXT("Outcome '%s' is not a row in %s"),
			*OutcomeKey.ToString(), *OutcomeTablePath);
		return false;
	}

	if (!Row->bImplemented)
	{
		UE_LOG(LogDungeonDifficulty, Verbose, TEXT("Outcome '%s' is a stub (bImplemented = false)"),
			*OutcomeKey.ToString());
		return false;
	}

	OutValue = Row->GetValueForTier(Tier);
	return true;
}

float UDungeonDifficultySubsystem::GetWorkerInterruptBank(const double CompletedWork, const double TotalWork)
{
	return GetWorkerInterruptBankForTier(CompletedWork, TotalWork, Difficulty);
}

float UDungeonDifficultySubsystem::GetWorkerInterruptBankForTier(const double CompletedWork, const double TotalWork, const EDungeonRunDifficulty Tier)
{
	double Cap = 0.0;

	const FDifficultyOutcomeRow* Row = FindOutcomeRow(WorkerJobInterruptKey);
	if (Row == nullptr)
	{
		UE_LOG(LogDungeonDifficulty, Warning, TEXT("WorkerJobInterrupt row missing; banking 0 work"));
	}
	else
	{
		Cap = FMath::Clamp(Row->GetValueForTier(Tier), 0.0, 1.0);
	}

	const double Banked = FMath::Min(FMath::Max(CompletedWork, 0.0), TotalWork * Cap);

	UE_LOG(LogDungeonDifficulty, Log, TEXT("WorkerJobInterrupt %s: Completed=%.2f Total=%.2f Banked=%.2f"),
		*DungeonDifficultyPrivate::TierName(Tier), CompletedWork, TotalWork, Banked);

	return static_cast<float>(Banked);
}

namespace DungeonDifficultyPrivate
{
	/** Debug hook: logs the banked work for all three tiers so the formula is verifiable in PIE. */
	static FAutoConsoleCommandWithWorldAndArgs GDungeonDifficultyTestBank(
		TEXT("Dungeon.Difficulty.TestBank"),
		TEXT("Logs WorkerJobInterrupt banked work for all three tiers. Usage: Dungeon.Difficulty.TestBank <CompletedWork> <TotalWork>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const double CompletedWork = Args.Num() > 0 ? FCString::Atod(*Args[0]) : 80.0;
			const double TotalWork = Args.Num() > 1 ? FCString::Atod(*Args[1]) : 100.0;

			UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
			UDungeonDifficultySubsystem* Subsystem = GameInstance != nullptr
				? UGameInstance::GetSubsystem<UDungeonDifficultySubsystem>(GameInstance)
				: nullptr;

			if (Subsystem == nullptr)
			{
				UE_LOG(LogDungeonDifficulty, Warning, TEXT("Dungeon.Difficulty.TestBank: no difficulty subsystem (is a world running?)"));
				return;
			}

			UE_LOG(LogDungeonDifficulty, Log, TEXT("Dungeon.Difficulty.TestBank Completed=%.2f Total=%.2f"), CompletedWork, TotalWork);
			for (const EDungeonRunDifficulty Tier : AllTiers())
			{
				Subsystem->GetWorkerInterruptBankForTier(CompletedWork, TotalWork, Tier);
			}
		}));
}
