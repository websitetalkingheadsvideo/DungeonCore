// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Denizen/DungeonSneakerTypes.h"
#include "Map/DungeonMapTypes.h"
#include "Run/DungeonRunDifficulty.h"
#include "Run/DungeonRunSettings.h"
#include "DungeonSnapshot.generated.h"

/** Bumped whenever the layout of FDungeonSnapshot changes; mismatched saves are rejected. */
constexpr int32 DungeonSnapshotVersion = 5;

/**
 * One instanced-mesh component's placed instances, in instance-index order.
 *
 * Index i in Transforms is instance i of the component it was captured from. Nothing ever
 * removes an instance from the middle of one of the grid's item components, so restoring the
 * transforms in order reproduces every BP_DungeonGrid.ItemInst value exactly.
 */
USTRUCT(BlueprintType)
struct FDungeonInstanceGroup
{
    GENERATED_BODY()

    /** World-space transforms, one per instance. */
    UPROPERTY(BlueprintReadWrite)
    TArray<FTransform> Transforms;
};

/**
 * A complete rundown of the player's dungeon.
 *
 * Only durable state lives here. Anything BP_DungeonGrid rebuilds on demand (rock/floor/fog
 * instances, item labels, monster bodies, the selection ring, BFS scratch buffers) is
 * deliberately absent: Rebuild() and the monster spawn path regenerate those from this data.
 */
USTRUCT(BlueprintType)
struct FDungeonSnapshot
{
    GENERATED_BODY()

    /** Layout version of this payload. */
    UPROPERTY(BlueprintReadWrite)
    int32 Version = DungeonSnapshotVersion;

    // ---- Grid geometry ---------------------------------------------------

    UPROPERTY(BlueprintReadWrite)
    int32 GridSize = 0;

    UPROPERTY(BlueprintReadWrite)
    double CellSize = 0.0;

    /** 0 wall / 1 dug cell, one entry per grid square. */
    UPROPERTY(BlueprintReadWrite)
    TArray<int32> Cells;

    UPROPERTY(BlueprintReadWrite)
    TArray<bool> Revealed;

    /** Room index per square; 0 means "not in a room". */
    UPROPERTY(BlueprintReadWrite)
    TArray<int32> RoomId;

    UPROPERTY(BlueprintReadWrite)
    int32 RoomCount = 0;

    UPROPERTY(BlueprintReadWrite)
    int32 ThemeIndex = 0;

    UPROPERTY(BlueprintReadWrite)
    int32 FamilyIndex = 0;

    /** Random-tier spawn chance tier: 0 = Low (0.1%), 1 = Medium (1%), 2 = High (5%). */
    UPROPERTY(BlueprintReadWrite)
    int32 Randomness = 1;

    /**
     * Run-wide difficulty tier, written by BP_DungeonGrid from UDungeonDifficultySubsystem and
     * read back on load so a resumed run keeps the tier it started on. Defaults to Standard.
     */
    UPROPERTY(BlueprintReadWrite)
    EDungeonRunDifficulty Difficulty = EDungeonRunDifficulty::Standard;

    /**
     * Map size the run was started on. Restored into UDungeonRunSettingsSubsystem before
     * BP_DungeonGrid rebuilds, so a loaded 49x49 run does not shrink back to the default.
     */
    UPROPERTY(BlueprintReadWrite)
    EDungeonMapSize MapSize = EDungeonMapSize::Medium;

    /**
     * The run's single seed, rolled once on Start Game by WBP_NewGame and restored into
     * UDungeonRunSettingsSubsystem before BP_DungeonGrid rebuilds. Every stratum layout derives
     * from this plus a stratum index, so a reloaded run regenerates the same mountain whatever
     * order the strata were unlocked in.
     */
    UPROPERTY(BlueprintReadWrite)
    int32 RunSeed = 0;

    /**
     * Every hidden place in the run, found or not. Saves made before places existed load with none,
     * which is right for them: their rock was dug without any. Added without a version bump for that reason.
     */
    UPROPERTY(BlueprintReadWrite)
    TArray<FDungeonLocation> Locations;

    /** Gollum, once his island is found. Older saves load with him inactive. No version bump, as above. */
    UPROPERTY(BlueprintReadWrite)
    FDungeonSneakerSave Sneaker;

    UPROPERTY(BlueprintReadWrite)
    int32 RevealRadius = 0;

    // ---- Resources -------------------------------------------------------

    UPROPERTY(BlueprintReadWrite)
    double Mana = 0.0;

    UPROPERTY(BlueprintReadWrite)
    double MaxMana = 0.0;

    UPROPERTY(BlueprintReadWrite)
    double ManaRegen = 0.0;

    UPROPERTY(BlueprintReadWrite)
    double DigCost = 0.0;

    UPROPERTY(BlueprintReadWrite)
    double DigCostBase = 0.0;

    UPROPERTY(BlueprintReadWrite)
    int32 DigCount = 0;

    UPROPERTY(BlueprintReadWrite)
    bool BossSpawned = false;

    UPROPERTY(BlueprintReadWrite)
    bool RingMade = false;

    // ---- Placed props ----------------------------------------------------

    /** Item id + 1 per square; 0 is empty. */
    UPROPERTY(BlueprintReadWrite)
    TArray<int32> Placed;

    /** Instance index inside the owning component, per square. */
    UPROPERTY(BlueprintReadWrite)
    TArray<int32> ItemInst;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> ItemYaw;

    UPROPERTY(BlueprintReadWrite)
    int32 SelectedItem = 0;

    /** One group per item component, in the fixed order the BP passes them in. */
    UPROPERTY(BlueprintReadWrite)
    TArray<FDungeonInstanceGroup> ItemGroups;

    // ---- Wall lamps ------------------------------------------------------

    /** Packed wall cell per lamp, as BP maintains it today. */
    UPROPERTY(BlueprintReadWrite)
    TArray<int32> LampWall;

    /** Room cell the lamp was placed from, plus the direction toward its wall. */
    UPROPERTY(BlueprintReadWrite)
    TArray<int32> LampCellX;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> LampCellY;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> LampDirX;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> LampDirY;

    // ---- Workers and monsters -------------------------------------------

    UPROPERTY(BlueprintReadWrite)
    int32 WorkerCount = 0;

    UPROPERTY(BlueprintReadWrite)
    int32 MapTableCount = 0;

    /** Loot Baits the player may still place for free, from looted camps. */
    UPROPERTY(BlueprintReadWrite)
    int32 FreeLootBaits = 0;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> MonsterIdx;

    /**
     * Random variant slot per monster: 0 = the planned family+tier body, 1..N = that family's
     * Random variant (for Evil Fairies N selects which of the four Fey skins). Stored as an int
     * rather than a bool so the restore path can replay the exact body and its walk clip.
     */
    UPROPERTY(BlueprintReadWrite)
    TArray<int32> MonsterRandom;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> MonsterCell;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> MonsterTarget;

    UPROPERTY(BlueprintReadWrite)
    TArray<int32> MonsterNext;

    UPROPERTY(BlueprintReadWrite)
    TArray<bool> MonsterManual;

    UPROPERTY(BlueprintReadWrite)
    TArray<bool> MonsterMoving;

    UPROPERTY(BlueprintReadWrite)
    TArray<FVector> MonsterOfs;

    UPROPERTY(BlueprintReadWrite)
    TArray<FVector> MonsterPos;

    // ---- Camera ----------------------------------------------------------

    UPROPERTY(BlueprintReadWrite)
    double CamYaw = 0.0;

    UPROPERTY(BlueprintReadWrite)
    double CamDist = 0.0;

    UPROPERTY(BlueprintReadWrite)
    double CamPitch = 0.0;

    UPROPERTY(BlueprintReadWrite)
    FVector CamPivot = FVector::ZeroVector;
};
