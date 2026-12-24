// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Map/DungeonMapTypes.h"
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

	/** Sets mana per second when bApply is true. Returns the current rate either way. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	float DebugSetManaRegen(bool bApply, float Rate);
	virtual float DebugSetManaRegen_Implementation(bool bApply, float Rate);

	/** Number of cells along one side of the square grid. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	int32 DebugGetGridSide();
	virtual int32 DebugGetGridSide_Implementation();

	/** Cell under the mouse as Y * side + X, or -1 when the mouse is not over the grid. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	int32 DebugGetCursorCell();
	virtual int32 DebugGetCursorCell_Implementation();

	/** Digs a free disc of cells, skipping mountain and open floor. Returns how many were dug. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	int32 DebugDig(int32 X, int32 Y, int32 Radius);
	virtual int32 DebugDig_Implementation(int32 X, int32 Y, int32 Radius);

	/** Places a store item through TryPlace without spending mana. False when the cell can't take it. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	bool DebugPlaceItem(int32 ItemIndex, int32 X, int32 Y);
	virtual bool DebugPlaceItem_Implementation(int32 ItemIndex, int32 X, int32 Y);

	/** Spawns by index into MonsterNames (family * 4 + tier). False when the cell isn't open floor. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	bool DebugSpawnMonster(int32 MonsterIndex, int32 X, int32 Y);
	virtual bool DebugSpawnMonster_Implementation(int32 MonsterIndex, int32 X, int32 Y);

	/** Applies a theme, or only reads it when Index is negative. Returns the current theme. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	int32 DebugSetTheme(int32 Index);
	virtual int32 DebugSetTheme_Implementation(int32 Index);

	/** Store item names, in the index order DebugPlaceItem expects. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	TArray<FString> DebugGetItemNames();
	virtual TArray<FString> DebugGetItemNames_Implementation();

	/** Monster names, in the index order DebugSpawnMonster expects. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	TArray<FString> DebugGetMonsterNames();
	virtual TArray<FString> DebugGetMonsterNames_Implementation();

	/** Saves the dungeon to a slot, overwriting it. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	bool DebugSaveSlot(int32 SlotIndex);
	virtual bool DebugSaveSlot_Implementation(int32 SlotIndex);

	/** Loads the dungeon from a slot. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	bool DebugLoadSlot(int32 SlotIndex);
	virtual bool DebugLoadSlot_Implementation(int32 SlotIndex);

	/**
	 * Removes placed items and/or monsters in a disc of cells, undoing what placing them changed.
	 * A negative Radius means the whole level. Digging is never undone. Returns how many were removed.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	int32 DebugClear(int32 X, int32 Y, int32 Radius, bool bItems, bool bMonsters);
	virtual int32 DebugClear_Implementation(int32 X, int32 Y, int32 Radius, bool bItems, bool bMonsters);

	/** Every hidden place in the run, found or not. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	TArray<FDungeonLocation> DebugGetLocations();
	virtual TArray<FDungeonLocation> DebugGetLocations_Implementation();

	/** Raw grid state for the dc.debug.grid overlay. OutDistances is the last BFS flood, -1 where it did not reach. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Dungeon|Debug")
	void DebugGetGridState(
		TArray<int32>& OutCells,
		TArray<bool>& OutMountain,
		TArray<int32>& OutBreachCells,
		TArray<int32>& OutDistances,
		int32& OutCoreCell,
		float& OutCellSize
	);
	virtual void DebugGetGridState_Implementation(
		TArray<int32>& OutCells,
		TArray<bool>& OutMountain,
		TArray<int32>& OutBreachCells,
		TArray<int32>& OutDistances,
		int32& OutCoreCell,
		float& OutCellSize
	);
};
