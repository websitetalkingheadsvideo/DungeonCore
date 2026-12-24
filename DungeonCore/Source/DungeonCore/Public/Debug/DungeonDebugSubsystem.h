// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DungeonDebugSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogDungeonDebug, Log, All);

/**
 * Single owner of the dc.* developer console commands.
 *
 * Commands are registered with IConsoleManager rather than as UFUNCTION(exec), so Unreal's own
 * console gets autocomplete, help text and DumpConsoleCommands for free, and a UMG console can
 * later forward a typed line to the same place instead of a second implementation.
 *
 * Handles are kept per instance and unregistered in Deinitialize. Initialize runs again for every
 * PIE session, and a static FAutoConsoleCommand would re-register the same name on the second run.
 *
 * This subsystem holds no game state. Every command that changes the dungeon goes through
 * IDungeonDebugTarget on BP_DungeonGrid, which is where mana and placement actually live.
 *
 * Registration is compiled out of Shipping. The commands themselves are ECVF_Cheat.
 */
UCLASS()
class DUNGEONCORE_API UDungeonDebugSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

private:
	using FCommandHandler = void (UDungeonDebugSubsystem::*)(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** Registers one command and keeps its handle, replacing any leftover of the same name. */
	void RegisterCommand(const TCHAR* Name, const TCHAR* Help, FCommandHandler Handler);

	void UnregisterAllCommands();

	/**
	 * The actor implementing IDungeonDebugTarget, or null with a reason already printed to Ar.
	 *
	 * Resolved on every call rather than cached: BP_DungeonGrid is spawned per run, so a pointer
	 * taken at Initialize would be null before the first run and stale after a restart.
	 */
	UObject* FindDungeonTarget(UWorld* World, FOutputDevice& Ar) const;

	/** dc.ping - proves registration, autocomplete and the output device are all working. */
	void HandlePing(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.mana [amount] - prints the pool with no argument, otherwise adds (negative subtracts). */
	void HandleMana(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** fog_clear / dc.fog.clear - reveals the whole level. */
	void HandleFogClear(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** fog_reset / dc.fog.reset - puts the normal fog back. */
	void HandleFogReset(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.manaregen [rate] - prints or sets mana per second. */
	void HandleManaRegen(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.dig [x y] [radius] - free dig, at the tile under the mouse when x y is left out. */
	void HandleDig(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.place <item> [x y] - free placement through the real TryPlace. */
	void HandlePlace(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.monster <name> [x y] - free monster of any family. */
	void HandleMonster(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.theme [name|0-3] - prints or switches the theme. */
	void HandleTheme(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.ff [0|1] - toggles fast-forward through UDungeonTimeSubsystem. */
	void HandleFastForward(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.pause [0|1] - toggles pause through UDungeonTimeSubsystem. */
	void HandlePause(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.save <0-2> - overwrites a save slot. */
	void HandleSave(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.load <0-2> - loads a save slot. */
	void HandleLoad(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.slots - lists the save slots. */
	void HandleSlots(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.clear [items|monsters|all] [level | x y] [radius] - removes placed items and monsters. */
	void HandleClear(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.locations - lists the hidden places and where they are. */
	void HandleLocations(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** dc.debug.grid [0|1] - toggles the cell-state overlay. */
	void HandleDebugGrid(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar);

	/** Redraws the overlay; runs on a timer so it follows digging and monster movement. */
	void DrawGridOverlay();

	void StopGridOverlay();

	FTimerHandle GridOverlayTimer;

	/** Owned by this instance, never static, so a PIE restart cannot double-register a name. */
	TArray<IConsoleObject*> RegisteredCommands;
};
