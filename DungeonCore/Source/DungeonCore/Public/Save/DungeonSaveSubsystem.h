// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Save/DungeonSnapshot.h"
#include "DungeonSaveSubsystem.generated.h"

class UDungeonSaveGame;
class UInstancedStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDungeonSaveSlotsChanged);

/**
 * Owns the three dungeon save slots.
 *
 * Slots are overwrite-only: saving to an occupied slot replaces it. The subsystem never touches
 * the "DungeonSettings" slot, and it does no gameplay work itself - BP_DungeonGrid hands it a
 * finished FDungeonSnapshot and applies the one it reads back.
 *
 * CaptureInstanceGroups / RestoreInstanceGroups exist so BP does not have to reimplement
 * TryPlace()'s placement maths: the transforms of the placed props are saved verbatim.
 */
UCLASS()
class DUNGEONCORE_API UDungeonSaveSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    /** Number of dungeon slots. Slot indices run 0..MaxSlots-1. */
    static constexpr int32 MaxSlots = 3;

    /** Writes Snapshot over whatever is in SlotIndex. Returns false if the index is invalid or the write failed. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Save")
    bool SaveToSlot(const int32 SlotIndex, const FDungeonSnapshot& Snapshot, const FString& Label);

    /** Reads SlotIndex into OutSnapshot. Returns false when the slot is empty or was written by a different snapshot version. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Save")
    bool LoadFromSlot(const int32 SlotIndex, FDungeonSnapshot& OutSnapshot);

    UFUNCTION(BlueprintPure, Category = "Dungeon|Save")
    bool DoesSlotExist(const int32 SlotIndex) const;

    /** One line for the Load / Save tab, e.g. "2026-11-19 14:03  -  12 rooms" or "Empty". */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Save")
    FString GetSlotSummary(const int32 SlotIndex) const;

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Save")
    void DeleteSlot(const int32 SlotIndex);

    /** Fires after a slot is written or deleted, so the tab can refresh its rows. */
    UPROPERTY(BlueprintAssignable, Category = "Dungeon|Save")
    FDungeonSaveSlotsChanged OnSlotsChanged;

    // ---- Instanced-mesh helpers -----------------------------------------

    /** Gathers every instance of every component, world space, index order preserved. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Save")
    static void CaptureInstanceGroups(const TArray<UInstancedStaticMeshComponent*>& Components, TArray<FDungeonInstanceGroup>& OutGroups);

    /** Clears each component and re-adds its transforms in order, so instance indices are unchanged. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Save")
    static void RestoreInstanceGroups(const TArray<UInstancedStaticMeshComponent*>& Components, const TArray<FDungeonInstanceGroup>& InGroups);

protected:
    static bool IsValidSlot(const int32 SlotIndex);

    static FString SlotNameFor(const int32 SlotIndex);

    /** Save-game user index; 0 is the default local player slot. */
    static constexpr int32 SaveUserIndex = 0;
};
