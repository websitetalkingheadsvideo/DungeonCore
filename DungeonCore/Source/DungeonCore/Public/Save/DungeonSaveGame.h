// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Save/DungeonSnapshot.h"
#include "DungeonSaveGame.generated.h"

/**
 * One dungeon slot, written by UDungeonSaveSubsystem.
 *
 * Slots are named "DungeonSlot_0".."DungeonSlot_2" and are entirely separate from the
 * "DungeonSettings" slot the settings subsystem owns.
 */
UCLASS()
class DUNGEONCORE_API UDungeonSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY()
    FDungeonSnapshot Snapshot;

    /** Player-facing slot name shown in the Load / Save tab. */
    UPROPERTY()
    FString SlotLabel;

    /** When the slot was written; shown next to the label. */
    UPROPERTY()
    FDateTime SavedAtUtc;

    /** Map the dungeon was saved on, so a slot from another map is not offered. */
    UPROPERTY()
    FString LevelName;
};
