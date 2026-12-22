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
