// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DungeonTimeSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDungeonTimeScaleChanged, float, NewScale);

/**
 * Owns the run's time scale: pause and a held fast-forward.
 *
 * This is the only place that writes world dilation, so two features can never fight over it.
 *
 * Pause is a hard simulation stop (SetGamePaused), never a zero dilation: timers would keep
 * advancing and GetTimeSeconds would drift while the game looked stopped.
 *
 * Fast-forward is held, not toggled, and single-rate. The random event scheduler measures its
 * cadence in game seconds, so 4x makes events arrive four times sooner in real time - that
 * exposure is the cost of skipping the wait, which is why fast-forward is never automatic.
 */
UCLASS()
class DUNGEONCORE_API UDungeonTimeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/**
	 * Applies or removes the fast-forward dilation. Refused while the game is paused and while a
	 * random event is in flight, so a choice prompt can never be sped through.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Time")
	void SetFastForwarding(const bool bEnabled);

	/** Hard pause. Clears fast-forward first, so unpausing never returns to a dilated world. */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Time")
	void SetPaused(const bool bPaused);

	/**
	 * Clears both flags and forces dilation back to normal. Call on run start and whenever a
	 * snapshot is applied: dilation is not saved, so a run saved while held would reload dilated.
	 */
	UFUNCTION(BlueprintCallable, Category = "Dungeon|Time")
	void ResetTime();

	UFUNCTION(BlueprintPure, Category = "Dungeon|Time")
	bool IsFastForwarding() const { return bFastForwarding; }

	UFUNCTION(BlueprintPure, Category = "Dungeon|Time")
	bool IsPaused() const { return bPaused; }

	/** Actual world dilation, which is what a label should read rather than the flag. */
	UFUNCTION(BlueprintPure, Category = "Dungeon|Time")
	float GetWorldTimeScale() const;

	/** Broadcast on every change, including the forced reset, so a label cannot disagree. */
	UPROPERTY(BlueprintAssignable, Category = "Dungeon|Time")
	FDungeonTimeScaleChanged OnTimeScaleChanged;

	static constexpr float FastForwardScale = 4.0f;
	static constexpr float NormalScale = 1.0f;

private:
	/** World from the game instance, or null before one exists. */
	UWorld* GetWorldForTime() const;

	bool bFastForwarding = false;
	bool bPaused = false;
};
