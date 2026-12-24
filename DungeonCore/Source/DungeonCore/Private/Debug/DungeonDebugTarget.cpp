// Copyright Epic Games, Inc. All Rights Reserved.

#include "Debug/DungeonDebugTarget.h"

#include "Debug/DungeonDebugSubsystem.h"

void IDungeonDebugTarget::DebugAddMana_Implementation(int32 Amount)
{
	UE_LOG(
		LogDungeonDebug,
		Warning,
		TEXT("DebugAddMana is not implemented on the dungeon grid; %d mana was not added."),
		Amount
	);
}

int32 IDungeonDebugTarget::DebugGetMana_Implementation()
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugGetMana is not implemented on the dungeon grid."));

	return 0;
}

int32 IDungeonDebugTarget::DebugSetFogCleared_Implementation(bool bCleared)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugSetFogCleared is not implemented on the dungeon grid."));

	return 0;
}

float IDungeonDebugTarget::DebugSetManaRegen_Implementation(bool bApply, float Rate)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugSetManaRegen is not implemented on the dungeon grid."));

	return 0.0f;
}

int32 IDungeonDebugTarget::DebugGetGridSide_Implementation()
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugGetGridSide is not implemented on the dungeon grid."));

	return 0;
}

int32 IDungeonDebugTarget::DebugGetCursorCell_Implementation()
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugGetCursorCell is not implemented on the dungeon grid."));

	return -1;
}

int32 IDungeonDebugTarget::DebugDig_Implementation(int32 X, int32 Y, int32 Radius)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugDig is not implemented on the dungeon grid."));

	return 0;
}

bool IDungeonDebugTarget::DebugPlaceItem_Implementation(int32 ItemIndex, int32 X, int32 Y)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugPlaceItem is not implemented on the dungeon grid."));

	return false;
}

bool IDungeonDebugTarget::DebugSpawnMonster_Implementation(int32 MonsterIndex, int32 X, int32 Y)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugSpawnMonster is not implemented on the dungeon grid."));

	return false;
}

int32 IDungeonDebugTarget::DebugSetTheme_Implementation(int32 Index)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugSetTheme is not implemented on the dungeon grid."));

	return -1;
}

TArray<FString> IDungeonDebugTarget::DebugGetItemNames_Implementation()
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugGetItemNames is not implemented on the dungeon grid."));

	return TArray<FString>();
}

TArray<FString> IDungeonDebugTarget::DebugGetMonsterNames_Implementation()
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugGetMonsterNames is not implemented on the dungeon grid."));

	return TArray<FString>();
}

bool IDungeonDebugTarget::DebugSaveSlot_Implementation(int32 SlotIndex)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugSaveSlot is not implemented on the dungeon grid."));

	return false;
}

bool IDungeonDebugTarget::DebugLoadSlot_Implementation(int32 SlotIndex)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugLoadSlot is not implemented on the dungeon grid."));

	return false;
}

int32 IDungeonDebugTarget::DebugClear_Implementation(int32 X, int32 Y, int32 Radius, bool bItems, bool bMonsters)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugClear is not implemented on the dungeon grid."));

	return 0;
}

TArray<FDungeonLocation> IDungeonDebugTarget::DebugGetLocations_Implementation()
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugGetLocations is not implemented on the dungeon grid."));

	return TArray<FDungeonLocation>();
}

void IDungeonDebugTarget::DebugGetGridState_Implementation(
	TArray<int32>& OutCells,
	TArray<bool>& OutMountain,
	TArray<int32>& OutBreachCells,
	TArray<int32>& OutDistances,
	int32& OutCoreCell,
	float& OutCellSize
)
{
	UE_LOG(LogDungeonDebug, Warning, TEXT("DebugGetGridState is not implemented on the dungeon grid."));

	OutCoreCell = INDEX_NONE;
	OutCellSize = 0.0f;
}
