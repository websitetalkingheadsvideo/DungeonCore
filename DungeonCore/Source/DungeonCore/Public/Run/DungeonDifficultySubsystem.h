// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Run/DungeonRunDifficulty.h"
#include "DungeonDifficultySubsystem.generated.h"

class UDataTable;

DECLARE_LOG_CATEGORY_EXTERN(LogDungeonDifficulty, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDungeonDifficultyChanged, EDungeonRunDifficulty, NewDifficulty);

/**
 * Single owner of the run's difficulty tier, and of the registry that scales outcomes by it.
 *
 * Lives on the game instance so the tier exists before BP_DungeonGrid spawns, survives level
 * travel, and is what gameplay reads instead of hard-coding three branches. The value is persisted
 * by BP_DungeonGrid inside FDungeonSnapshot - this subsystem never touches a save slot itself.
 *
 * Outcomes come from /Game/Data/DT_DifficultyOutcomes (FDifficultyOutcomeRow), so a new
 * difficulty-scaled behaviour is a new row rather than a code change.
 */
UCLASS()
class DUNGEONCORE_API UDungeonDifficultySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ---- Current run tier ------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Dungeon|Difficulty")
	EDungeonRunDifficulty GetDifficulty() const { return Difficulty; }

	/** Same value as the card's button index (0 Sanctuary, 1 Standard, 2 Iron Ley). */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Difficulty")
	int32 GetDifficultyIndex() const { return static_cast<int32>(Difficulty); }

	/** Written by WBP_NewGame on Start Game and by BP_DungeonGrid when a slot is loaded. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Difficulty")
	void SetDifficulty(const EDungeonRunDifficulty InDifficulty);

	/** Index form for UI code; anything outside 0..2 falls back to Standard. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Difficulty")
	void SetDifficultyFromIndex(const int32 InIndex);

	// ---- Outcome registry ------------------------------------------------

	/** Row for OutcomeKey, or nullptr. Loads the table on first use. */
	const FDifficultyOutcomeRow* FindOutcomeRow(const FName OutcomeKey);

	UDataTable* GetOutcomeTable();

	/** Value for the current run tier. False when the row is missing or still a stub. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Difficulty")
	bool GetOutcomeValue(const FName OutcomeKey, double& OutValue);

	/** Same lookup for an explicit tier, so a caller can compare tiers without changing the run. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Difficulty")
	bool GetOutcomeValueForTier(const FName OutcomeKey, const EDungeonRunDifficulty Tier, double& OutValue);

	/**
	 * v1 outcome WorkerJobInterrupt: how much of an interrupted worker job is banked.
	 *
	 * Banked = min(CompletedWork, TotalWork * cap), where cap is the WorkerJobInterrupt column of
	 * the current tier (Sanctuary 1.0, Standard 0.5, Iron Ley 0.0). Flee and death both use this.
	 * A missing row banks nothing rather than silently keeping progress.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Difficulty")
	float GetWorkerInterruptBank(const double CompletedWork, const double TotalWork);

	/** Per-tier form, used by the console command and by tests. */
	float GetWorkerInterruptBankForTier(const double CompletedWork, const double TotalWork, const EDungeonRunDifficulty Tier);

	UPROPERTY(BlueprintAssignable, Category = "Dungeon|Difficulty")
	FDungeonDifficultyChanged OnDifficultyChanged;

	/** Asset path of the outcome registry; there is no UDeveloperSettings in this project. */
	static const FString OutcomeTablePath;

	/** Row key of the v1 worker-interrupt outcome. */
	static const FName WorkerJobInterruptKey;

protected:
	/** Loads OutcomeTablePath once and caches it so it is not GC'd. */
	void LoadOutcomeTable();

	UPROPERTY(Transient)
	EDungeonRunDifficulty Difficulty = EDungeonRunDifficulty::Standard;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> CachedOutcomeTable = nullptr;
};
