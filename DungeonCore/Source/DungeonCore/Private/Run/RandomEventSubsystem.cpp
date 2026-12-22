// Copyright Epic Games, Inc. All Rights Reserved.

#include "Run/RandomEventSubsystem.h"

#include "DungeonCore.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Subsystems/SubsystemCollection.h"
#include "TimerManager.h"
#include "UObject/Class.h"

DEFINE_LOG_CATEGORY(LogDungeonEvents);

namespace DungeonEventsPrivate
{
	/** "LeySurge" -> "Ley Surge", so a debug key still reads as a sentence in the HUD. */
	FString SpacedName(const FName Key)
	{
		const FString Raw = Key.ToString();
		FString Out;
		Out.Reserve(Raw.Len() + 8);

		for (int32 Index = 0; Index < Raw.Len(); ++Index)
		{
			const TCHAR Char = Raw[Index];
			if (Index > 0 && FChar::IsUpper(Char) && !FChar::IsUpper(Raw[Index - 1]) && !FChar::IsDigit(Raw[Index - 1]))
			{
				Out.AppendChar(TEXT(' '));
			}
			Out.AppendChar(Char);
		}

		return Out.IsEmpty() ? Raw : Out;
	}

	/** How many trailing history entries are banes. */
	int32 TrailingBaneStreak(const TArray<FDungeonRandomEventRecord>& Records)
	{
		int32 Streak = 0;
		for (int32 Index = Records.Num() - 1; Index >= 0; --Index)
		{
			if (!Records[Index].bBane)
			{
				break;
			}
			++Streak;
		}
		return Streak;
	}
}

void URandomEventSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadCatalog();

	UE_LOG(LogDungeonEvents, Log, TEXT("Random event subsystem ready; scheduler stopped"));
}

void URandomEventSubsystem::Deinitialize()
{
	StopScheduler();
	Super::Deinitialize();
}

double URandomEventSubsystem::GetNowSeconds() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance != nullptr ? GameInstance->GetWorld() : nullptr;
	return World != nullptr ? World->GetTimeSeconds() : -1.0;
}

float URandomEventSubsystem::GetIntervalSeconds() const
{
	return DungeonRunSettings::EventCheckIntervalSeconds;
}

double URandomEventSubsystem::GetElapsedRunSeconds() const
{
	const double Now = GetNowSeconds();
	if (Now < 0.0 || RunStartSeconds < 0.0)
	{
		return -1.0;
	}

	return Now - RunStartSeconds;
}

void URandomEventSubsystem::SetDefenderCount(const int32 InCount)
{
	const int32 Clamped = FMath::Max(0, InCount);
	if (DefenderCount == Clamped)
	{
		return;
	}

	DefenderCount = Clamped;
	UE_LOG(LogDungeonEvents, Log, TEXT("Defender count is now %d (workers excluded)"), DefenderCount);
}

void URandomEventSubsystem::LoadCatalog()
{
	Catalog.Reset();
	bLoggedEmptyCatalog = false;

	UDataTable* Table = EventTablePath.LoadSynchronous();
	if (Table == nullptr)
	{
		UE_LOG(LogDungeonEvents, Error, TEXT("Event table not found at %s; the random event pool is empty"),
			*EventTablePath.ToString());
		return;
	}

	for (const TPair<FName, uint8*>& Row : Table->GetRowMap())
	{
		const FDungeonRandomEventRow* Authored = reinterpret_cast<const FDungeonRandomEventRow*>(Row.Value);
		if (Authored == nullptr)
		{
			continue;
		}

		FDungeonRandomEventDef& Def = Catalog.AddDefaulted_GetRef();
		Def.EventKey = Row.Key;
		Def.DisplayName = Authored->DisplayName;
		Def.bBane = Authored->bBane;
		Def.Weight = Authored->Weight;
		Def.Target = Authored->Target;
		Def.Cell = Authored->Cell;
		Def.MinRunSeconds = Authored->MinRunSeconds;
		Def.MinDefenders = Authored->MinDefenders;
	}

	UE_LOG(LogDungeonEvents, Log, TEXT("Loaded %d random event row%s from %s"),
		Catalog.Num(), Catalog.Num() == 1 ? TEXT("") : TEXT("s"), *EventTablePath.ToString());

	if (Catalog.Num() == 0)
	{
		UE_LOG(LogDungeonEvents, Warning, TEXT("%s has no rows; the random event pool is empty"),
			*EventTablePath.ToString());
	}
}

void URandomEventSubsystem::StartScheduler(const int32 InRandomnessIndex)
{
	if (InRandomnessIndex >= 0)
	{
		RandomnessIndex = FMath::Clamp(InRandomnessIndex, 0, 2);
	}

	const UGameInstance* GameInstance = GetGameInstance();
	UWorld* World = GameInstance != nullptr ? GameInstance->GetWorld() : nullptr;
	if (World == nullptr)
	{
		UE_LOG(LogDungeonEvents, Warning, TEXT("StartScheduler called with no world; scheduler stays off"));
		return;
	}

	StopScheduler();

	// The ramp measures run age from here: a restart mid-run keeps the age it already earned.
	RunStartSeconds = GetNowSeconds();

	const float Interval = GetIntervalSeconds();
	World->GetTimerManager().SetTimer(
		SchedulerHandle,
		FTimerDelegate::CreateUObject(this, &URandomEventSubsystem::OnSchedulerTick),
		Interval,
		/*bLoop*/ true);

	UE_LOG(LogDungeonEvents, Log, TEXT("Scheduler started; checks every %.0fs, fire chance %.2f (Randomness %d)"),
		Interval, DungeonRunSettings::GetEventRollChance(RandomnessIndex), RandomnessIndex);
}

void URandomEventSubsystem::StopScheduler()
{
	if (!SchedulerHandle.IsValid())
	{
		return;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	UWorld* World = GameInstance != nullptr ? GameInstance->GetWorld() : nullptr;
	if (World != nullptr)
	{
		World->GetTimerManager().ClearTimer(SchedulerHandle);
	}

	SchedulerHandle.Invalidate();
	UE_LOG(LogDungeonEvents, Log, TEXT("Scheduler stopped"));
}

bool URandomEventSubsystem::IsSchedulerRunning() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance != nullptr ? GameInstance->GetWorld() : nullptr;
	return SchedulerHandle.IsValid() && World != nullptr && World->GetTimerManager().IsTimerActive(SchedulerHandle);
}

void URandomEventSubsystem::SetTutorialActive(const bool bActive)
{
	if (bTutorialActive == bActive)
	{
		return;
	}

	bTutorialActive = bActive;
	UE_LOG(LogDungeonEvents, Log, TEXT("Gate 'tutorial' set to %s"), bTutorialActive ? TEXT("blocking") : TEXT("open"));
}

void URandomEventSubsystem::SetCoreDefenseActive(const bool bActive)
{
	if (bCoreDefenseActive == bActive)
	{
		return;
	}

	bCoreDefenseActive = bActive;
	UE_LOG(LogDungeonEvents, Log, TEXT("Gate 'core-defense' set to %s"), bCoreDefenseActive ? TEXT("blocking") : TEXT("open"));
}

void URandomEventSubsystem::SetEventInFlight(const bool bInFlight)
{
	bEventInFlight = bInFlight;
	UE_LOG(LogDungeonEvents, Log, TEXT("Gate 'one-in-flight' set to %s"), bEventInFlight ? TEXT("blocking") : TEXT("open"));
}

void URandomEventSubsystem::OnSchedulerTick()
{
	// The check interval is fixed; Randomness decides whether this check fires at all. A missed
	// check is skipped rather than banked, so a quiet run stays quiet.
	const float Chance = DungeonRunSettings::GetEventRollChance(RandomnessIndex);
	const double Roll = FMath::FRandRange(0.0, 1.0);

	if (Roll >= static_cast<double>(Chance))
	{
		UE_LOG(LogDungeonEvents, Log, TEXT("Event check missed: roll %.3f vs chance %.3f (Randomness %d)"),
			Roll, Chance, RandomnessIndex);
		return;
	}

	AttemptEvent(/*bUseForcedKey*/ false, NAME_None);
}

bool URandomEventSubsystem::EvaluateGates(FString& OutGate) const
{
	if (bTutorialActive)
	{
		OutGate = TEXT("tutorial");
		return false;
	}

	if (bCoreDefenseActive)
	{
		OutGate = TEXT("core-defense");
		return false;
	}

	if (bEventInFlight)
	{
		OutGate = TEXT("one-in-flight");
		return false;
	}

	if (LastFireSeconds >= 0.0 && CooldownSecondsAfterFire > 0.0f)
	{
		const double Now = GetNowSeconds();
		if (Now >= 0.0 && (Now - LastFireSeconds) < static_cast<double>(CooldownSecondsAfterFire))
		{
			OutGate = FString::Printf(TEXT("cooldown (%.1fs of %.1fs left)"),
				static_cast<double>(CooldownSecondsAfterFire) - (Now - LastFireSeconds),
				static_cast<double>(CooldownSecondsAfterFire));
			return false;
		}
	}

	OutGate.Reset();
	return true;
}

bool URandomEventSubsystem::PickWeightedEvent(FDungeonRandomEventDef& OutDef) const
{
	const bool bAllowBane = DungeonEventsPrivate::TrailingBaneStreak(History) < 3;

	// Ramp: a row joins the pool only once the run is old enough and defended enough. This is a
	// pool filter, not a gate: a gentle event can still fire while a punishing one waits.
	const double ElapsedSeconds = GetElapsedRunSeconds();
	const auto IsEligible = [ElapsedSeconds, this](const FDungeonRandomEventDef& Def)
	{
		if (Def.MinRunSeconds > 0)
		{
			if (ElapsedSeconds < 0.0 || ElapsedSeconds < static_cast<double>(Def.MinRunSeconds))
			{
				return false;
			}
		}

		return DefenderCount >= Def.MinDefenders;
	};

	double TotalWeight = 0.0;
	for (const FDungeonRandomEventDef& Def : Catalog)
	{
		if (Def.Weight <= 0.0f)
		{
			continue;
		}
		if (!bAllowBane && Def.bBane)
		{
			continue;
		}
		if (!IsEligible(Def))
		{
			continue;
		}
		TotalWeight += static_cast<double>(Def.Weight);
	}

	if (TotalWeight <= 0.0)
	{
		return false;
	}

	double Roll = FMath::FRandRange(0.0, TotalWeight);
	for (const FDungeonRandomEventDef& Def : Catalog)
	{
		if (Def.Weight <= 0.0f)
		{
			continue;
		}
		if (!bAllowBane && Def.bBane)
		{
			continue;
		}
		if (!IsEligible(Def))
		{
			continue;
		}

		Roll -= static_cast<double>(Def.Weight);
		if (Roll <= 0.0)
		{
			OutDef = Def;
			return true;
		}
	}

	return false;
}

void URandomEventSubsystem::FireEvent(const FDungeonRandomEventDef& Def)
{
	FDungeonRandomEventRecord Record;
	Record.EventKey = Def.EventKey;
	Record.DisplayName = Def.DisplayName.IsEmpty() ? DungeonEventsPrivate::SpacedName(Def.EventKey) : Def.DisplayName;
	Record.bBane = Def.bBane;
	Record.ResolvedAtSeconds = GetNowSeconds();
	Record.Target = Def.Target;
	Record.Cell = Def.Cell;

	History.Add(Record);
	if (MaxHistoryEntries > 0 && History.Num() > MaxHistoryEntries)
	{
		History.RemoveAt(0, History.Num() - MaxHistoryEntries, EAllowShrinking::No);
	}

	LastFireSeconds = Record.ResolvedAtSeconds;

	UE_LOG(LogDungeonEvents, Log, TEXT("Event fired: %s (key %s, bane %s) - history is now %d entr%s"),
		*Record.DisplayName,
		*Record.EventKey.ToString(),
		Record.bBane ? TEXT("yes") : TEXT("no"),
		History.Num(), History.Num() == 1 ? TEXT("y") : TEXT("ies"));

	bEventInFlight = true;
	OnRandomEventResolved.Broadcast(Record.EventKey, Record.DisplayName, Record.Target, Record.Cell);
	bEventInFlight = false;
}

bool URandomEventSubsystem::AttemptEvent(const bool bUseForcedKey, const FName ForcedKey)
{
	FString BlockingGate;
	if (!EvaluateGates(BlockingGate))
	{
		UE_LOG(LogDungeonEvents, Log, TEXT("Event blocked by gate '%s'%s"),
			*BlockingGate,
			bUseForcedKey ? TEXT(" (force-fire)") : TEXT(""));
		return false;
	}

	if (bUseForcedKey)
	{
		FDungeonRandomEventDef Def;

		const FDungeonRandomEventDef* CatalogEntry = Catalog.FindByPredicate(
			[&ForcedKey](const FDungeonRandomEventDef& Candidate) { return Candidate.EventKey == ForcedKey; });

		if (CatalogEntry != nullptr)
		{
			Def = *CatalogEntry;
		}
		else
		{
			Def.EventKey = ForcedKey;
			Def.DisplayName = DungeonEventsPrivate::SpacedName(ForcedKey);
			Def.bBane = false;
			Def.Weight = 1.0f;
		}

		FireEvent(Def);
		return true;
	}

	if (Catalog.Num() == 0)
	{
		// Once per load state, not once per roll: an empty table is a content problem, and repeating
		// the warning every interval buries the log.
		if (!bLoggedEmptyCatalog)
		{
			bLoggedEmptyCatalog = true;
			UE_LOG(LogDungeonEvents, Warning, TEXT("Event roll had no event: the catalog is empty (check DT_RandomEvents)"));
		}
		return false;
	}

	if (DungeonEventsPrivate::TrailingBaneStreak(History) >= 3)
	{
		const bool bAnyNonBane = Catalog.ContainsByPredicate(
			[](const FDungeonRandomEventDef& Candidate) { return !Candidate.bBane && Candidate.Weight > 0.0f; });

		if (!bAnyNonBane)
		{
			UE_LOG(LogDungeonEvents, Log, TEXT("Event blocked by gate 'bane-streak': three banes in a row and no non-bane in the pool"));
			return false;
		}

		UE_LOG(LogDungeonEvents, Log, TEXT("Gate 'bane-streak' active: three banes in a row, picking a non-bane"));
	}

	FDungeonRandomEventDef Picked;
	if (!PickWeightedEvent(Picked))
	{
		UE_LOG(LogDungeonEvents, Log, TEXT("Event roll had no event: no row is eligible yet (run %.0fs, %d defender%s)"),
			GetElapsedRunSeconds(), DefenderCount, DefenderCount == 1 ? TEXT("") : TEXT("s"));
		return false;
	}

	FireEvent(Picked);
	return true;
}

bool URandomEventSubsystem::TryFireEvent()
{
	return AttemptEvent(/*bUseForcedKey*/ false, NAME_None);
}

bool URandomEventSubsystem::ForceFireForDebug(const FName EventKey)
{
	if (EventKey.IsNone())
	{
		UE_LOG(LogDungeonEvents, Warning, TEXT("ForceFireForDebug needs an event key"));
		return false;
	}

	return AttemptEvent(/*bUseForcedKey*/ true, EventKey);
}

namespace DungeonEventsPrivate
{
	/** Debug hook: force-fires an event by key without waiting for the timer. */
	static FAutoConsoleCommandWithWorldAndArgs GDungeonEventsForceFire(
		TEXT("Dungeon.Events.ForceFire"),
		TEXT("Force-fires a random event through the normal gates. Usage: Dungeon.Events.ForceFire <EventKey>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UGameInstance* GameInstance = World != nullptr ? World->GetGameInstance() : nullptr;
			URandomEventSubsystem* Subsystem = GameInstance != nullptr
				? UGameInstance::GetSubsystem<URandomEventSubsystem>(GameInstance)
				: nullptr;

			if (Subsystem == nullptr)
			{
				UE_LOG(LogDungeonEvents, Warning, TEXT("Dungeon.Events.ForceFire: no random event subsystem (is a world running?)"));
				return;
			}

			const FName Key = Args.Num() > 0 ? FName(*Args[0]) : FName(TEXT("LeySurge"));
			const bool bFired = Subsystem->ForceFireForDebug(Key);
			UE_LOG(LogDungeonEvents, Log, TEXT("Dungeon.Events.ForceFire %s -> %s"),
				*Key.ToString(), bFired ? TEXT("fired") : TEXT("blocked"));
		}));
}
