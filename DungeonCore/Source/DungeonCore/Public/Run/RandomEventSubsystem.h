// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/DataTable.h"
#include "Run/DungeonRunSettings.h"
#include "RandomEventSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogDungeonEvents, Log, All);

/** Where a random event happens. Resolved by BP_DungeonGrid, the only thing that knows cells. */
UENUM(BlueprintType)
enum class ERandomEventTarget : uint8
{
	/** Nowhere in particular; announce only, the camera does not move. */
	Global UMETA(DisplayName = "Global"),

	/** The dungeon core cell. */
	Core UMETA(DisplayName = "Core"),

	/** The most recent cell added to BreachCells. */
	Breach UMETA(DisplayName = "Breach"),

	/** A room other than the core room. */
	RandomRoom UMETA(DisplayName = "Random Room"),

	/** The Cell column, for hand-placed content. */
	ExplicitCell UMETA(DisplayName = "Explicit Cell")
};

/**
 * One authored row of DT_RandomEvents.
 *
 * The row NAME is the event key, so there is no EventKey column and the key exists once.
 * MinRunSeconds and MinDefenders keep a punishing row out of the pool early in a run: a dungeon
 * with nothing defending it must not be invaded. MinDefenders counts combat-capable monsters
 * only - workers are off expanding the dungeon, not defending, and the caller excludes them.
 */
USTRUCT(BlueprintType)
struct FDungeonRandomEventRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Text the HUD announces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	bool bBane = false;

	/** Relative likelihood inside the pool. Rows at or below zero are never picked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	float Weight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	ERandomEventTarget Target = ERandomEventTarget::Global;

	/** Only read when Target is ExplicitCell. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	int32 Cell = -1;

	/** Seconds the run must have been going before this row may be drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	int32 MinRunSeconds = 0;

	/** Living combat-capable monsters required before this row may be drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	int32 MinDefenders = 0;
};

/** One event that has already resolved, newest last. */
USTRUCT(BlueprintType)
struct FDungeonRandomEventRecord
{
	GENERATED_BODY()

	/** Catalog key, or the key passed to ForceFireForDebug. */
	UPROPERTY(BlueprintReadWrite, Category = "RandomEvents")
	FName EventKey;

	/** Text the HUD announces. */
	UPROPERTY(BlueprintReadWrite, Category = "RandomEvents")
	FString DisplayName;

	/** True for a bane (punishing) event; used by the three-in-a-row bane guard. */
	UPROPERTY(BlueprintReadWrite, Category = "RandomEvents")
	bool bBane = false;

	/** World seconds when it resolved. */
	UPROPERTY(BlueprintReadWrite, Category = "RandomEvents")
	double ResolvedAtSeconds = 0.0;

	/** Where it should have happened, and the cell the grid resolved for it. */
	UPROPERTY(BlueprintReadWrite, Category = "RandomEvents")
	ERandomEventTarget Target = ERandomEventTarget::Global;

	UPROPERTY(BlueprintReadWrite, Category = "RandomEvents")
	int32 Cell = -1;
};

/**
 * One entry of the event pool, built from a DT_RandomEvents row at load.
 *
 * Runtime mirror of FDungeonRandomEventRow, plus the EventKey the row name supplies. Kept as a
 * separate type so the authored table and the pool cannot drift apart.
 */
USTRUCT(BlueprintType)
struct FDungeonRandomEventDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	FName EventKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	bool bBane = false;

	/** Relative likelihood inside the pool. Entries at or below zero are never picked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	float Weight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	ERandomEventTarget Target = ERandomEventTarget::Global;

	/** Only read when Target is ExplicitCell. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	int32 Cell = -1;

	/** Ramp: run age required before this entry may be drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	int32 MinRunSeconds = 0;

	/** Ramp: combat-capable monsters required before this entry may be drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomEvents")
	int32 MinDefenders = 0;
};

/**
 * Fired once per resolved event. Target and Cell describe where it happened; Cell is -1 for
 * Global, and BP_DungeonGrid resolves the rest against the live grid because only it knows cells.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FDungeonRandomEventResolved, FName, EventKey, FString, DisplayName, ERandomEventTarget, Target, int32, Cell);

/**
 * Owns the Random Event cadence and the rules about when an event may fire.
 *
 * Lives on the game instance, not on the grid: the timer must survive level travel and the
 * history has to outlive a single actor. It fires nothing on its own until StartScheduler is
 * called by BP_DungeonGrid.BeginPlay, and it announces through OnRandomEventResolved rather
 * than reaching into the HUD itself.
 *
 * Gates, in the order they are evaluated: tutorial active, core defense active, an event
 * already in flight, cooldown after the previous fire, and three banes in a row forcing a
 * non-bane pick. Every gate decision and every fire logs through LogDungeonEvents.
 */
UCLASS()
class DUNGEONCORE_API URandomEventSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- Lifetime --------------------------------------------------------

	/**
	 * Starts (or restarts) the cadence timer. InRandomnessIndex is the run's single Randomness
	 * value (0 Low, 1 Medium, 2 High); the scheduler keeps no tier of its own. A negative value
	 * keeps whatever was last set.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	void StartScheduler(const int32 InRandomnessIndex = 1);

	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	void StopScheduler();

	UFUNCTION(BlueprintPure, Category = "Dungeon|RandomEvents")
	bool IsSchedulerRunning() const;

	/** Seconds between scheduler checks. Fixed; RandomnessIndex sets the chance a check fires. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|RandomEvents")
	float GetIntervalSeconds() const;

	/** The Randomness value driving the cadence (0 Low, 1 Medium, 2 High). */
	UFUNCTION(BlueprintPure, Category = "Dungeon|RandomEvents")
	int32 GetRandomnessIndex() const { return RandomnessIndex; }

	// ---- Gates -----------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	void SetTutorialActive(const bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	void SetCoreDefenseActive(const bool bActive);

	/** Set by a resolver while an event is being applied; blocks a second fire. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	void SetEventInFlight(const bool bInFlight);

	// ---- Firing ----------------------------------------------------------

	/**
	 * Fires the named event through the same gates as a scheduled roll, ignoring only the empty
	 * catalog. Keeps ForceFire usable before the event pool exists.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	bool ForceFireForDebug(const FName EventKey);

	/** Rolls the pool now. False when a gate blocked it or the pool is empty. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	bool TryFireEvent();

	UPROPERTY(BlueprintAssignable, Category = "Dungeon|RandomEvents")
	FDungeonRandomEventResolved OnRandomEventResolved;

	/**
	 * Living combat-capable monster count, pushed by BP_DungeonGrid on spawn, removal and death.
	 * Workers are excluded by the caller: a worker digging is not a defender.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	void SetDefenderCount(const int32 InCount);

	/** Re-reads EventTablePath into Catalog. Called from Initialize, safe to call again. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|RandomEvents")
	void LoadCatalog();

	// ---- History ---------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Dungeon|RandomEvents")
	TArray<FDungeonRandomEventRecord> GetHistory() const { return History; }

	UFUNCTION(BlueprintPure, Category = "Dungeon|RandomEvents")
	int32 GetHistoryCount() const { return History.Num(); }

	// ---- Stub gates and pool ---------------------------------------------

	/** Tutorial has not finished; blocks every roll. Defaults to not blocking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|RandomEvents")
	bool bTutorialActive = false;

	/** Stub for the core-defense sequence; blocks every roll. Defaults to not blocking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|RandomEvents")
	bool bCoreDefenseActive = false;

	/** True while a resolver is applying an event. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|RandomEvents")
	bool bEventInFlight = false;

	/** Seconds after a fire during which no further event may roll. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|RandomEvents")
	float CooldownSecondsAfterFire = 30.0f;

	/** How many resolved events History keeps; oldest entries drop off first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|RandomEvents")
	int32 MaxHistoryEntries = 32;

	/** The authored pool, filled from EventTablePath by LoadCatalog. */
	UPROPERTY(BlueprintReadOnly, Category = "Dungeon|RandomEvents")
	TArray<FDungeonRandomEventDef> Catalog;

	/** DT_RandomEvents. Missing or unloadable logs an Error, never a silent empty pool. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon|RandomEvents")
	TSoftObjectPtr<UDataTable> EventTablePath =
		TSoftObjectPtr<UDataTable>(FSoftObjectPath(TEXT("/Game/Data/DT_RandomEvents.DT_RandomEvents")));

protected:
	/** Timer entry point: rolls the pool. */
	void OnSchedulerTick();

	/**
	 * Runs the gates in order and, when they pass, picks and fires one event.
	 * ForcedKey is only read when bUseForcedKey is true (debug force-fire).
	 */
	bool AttemptEvent(const bool bUseForcedKey, const FName ForcedKey);

	/** True when no gate blocks; OutGate names the one that did. */
	bool EvaluateGates(FString& OutGate) const;

	/** Weighted pick honoring the three-banes-in-a-row rule. False when nothing is eligible. */
	bool PickWeightedEvent(FDungeonRandomEventDef& OutDef) const;

	/** Records, announces and logs one resolved event. */
	void FireEvent(const FDungeonRandomEventDef& Def);

	/** World seconds, or -1 when there is no world yet. */
	double GetNowSeconds() const;

	/** Seconds since StartScheduler, or -1 when the run has not started. */
	double GetElapsedRunSeconds() const;

	FTimerHandle SchedulerHandle;

	/** Mirrors BP_DungeonGrid's single Randomness value; not an independent setting. */
	UPROPERTY(Transient)
	int32 RandomnessIndex = 1;

	UPROPERTY(Transient)
	TArray<FDungeonRandomEventRecord> History;

	UPROPERTY(Transient)
	double LastFireSeconds = -1.0;

	/** Stamped by StartScheduler; the ramp measures run age from here. */
	UPROPERTY(Transient)
	double RunStartSeconds = -1.0;

	/** Pushed by BP_DungeonGrid; excludes workers. */
	UPROPERTY(Transient)
	int32 DefenderCount = 0;

	/** Keeps the empty-catalog notice to one per load state instead of one per roll. */
	UPROPERTY(Transient)
	bool bLoggedEmptyCatalog = false;
};
