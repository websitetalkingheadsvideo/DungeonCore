// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DungeonDebugTarget.generated.h"

/**
 * What the dc.* console commands are allowed to ask of the live dungeon.
 *
 * Declared in C++ rather than as a BPI asset so the contract is versioned beside the commands
 * that call it, and so adding a command does not mean editing an asset.
 *
 * BP_DungeonGrid implements it: Class Settings > Interfaces > Add, then override the events.
 * Mana, placement and the rest of the economy live in that Blueprint, so every function here is
 * a request made of it - the console owns no game state of its own.
 *
 * Defaults log a warning instead of doing nothing, so an unimplemented event is visible in the
 * console rather than looking like a command that ran and had no effect.
 */
UINTERFACE(MinimalAPI, Blueprintable)
class UDungeonDebugTarget : public UInterface
{
	GENERATED_BODY()
};

class DUNGEONCORE_API IDungeonDebugTarget
{
	GENERATED_BODY()

public:
	/** Adds Amount to the dungeon's mana pool. Negative subtracts. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	void DebugAddMana(int32 Amount);
	virtual void DebugAddMana_Implementation(int32 Amount);

	/** Current mana, for the no-argument form of dc.mana. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	int32 DebugGetMana();
	virtual int32 DebugGetMana_Implementation();

	/**
	 * Reveals every cell, or puts back the fog the dug cells would normally leave.
	 * Must change the revealed state and repaint, not just hide the fog material.
	 * Returns the number of cells now revealed.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	int32 DebugSetFogCleared(bool bCleared);
	virtual int32 DebugSetFogCleared_Implementation(bool bCleared);
};
