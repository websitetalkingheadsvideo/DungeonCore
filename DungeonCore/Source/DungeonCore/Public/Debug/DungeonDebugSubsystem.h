// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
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
	/** Registers one command and keeps its handle, replacing any leftover of the same name. */
	void RegisterCommand(
		const TCHAR* Name,
		const TCHAR* Help,
		const FConsoleCommandWithWorldArgsAndOutputDeviceDelegate& Command
	);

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

	/** Owned by this instance, never static, so a PIE restart cannot double-register a name. */
	TArray<IConsoleObject*> RegisteredCommands;
};
