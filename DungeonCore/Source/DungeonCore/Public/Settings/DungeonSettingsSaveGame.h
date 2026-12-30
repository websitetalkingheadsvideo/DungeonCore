// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DungeonSettingsSaveGame.generated.h"

/**
 * Player settings persisted to the "DungeonSettings" save slot.
 *
 * This is the desired state only. Video values are mirrored into UGameUserSettings when
 * they are applied, and the master volume is applied to the engine Master sound class.
 */
UCLASS()
class DUNGEONCORE_API UDungeonSettingsSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    /** 0..1 linear scale applied to the engine Master sound class. */
    UPROPERTY()
    float MasterVolume = 1.0f;

    /** 0..1 linear music volume. */
    UPROPERTY()
    float MusicVolume = 1.0f;

    /** 0..1 linear sound-effects volume. */
    UPROPERTY()
    float EffectsVolume = 1.0f;

    /** Whether floating world labels over placed store items are shown. */
    UPROPERTY()
    bool bShowItemLabels = true;

    /** 0 = Fullscreen, 1 = WindowedFullscreen, 2 = Windowed (matches EWindowMode order). */
    UPROPERTY()
    int32 WindowModeIndex = 1;

    UPROPERTY()
    int32 ResolutionX = 1920;

    UPROPERTY()
    int32 ResolutionY = 1080;

    UPROPERTY()
    bool bVSync = true;

    /** 0 disables the frame rate cap. */
    UPROPERTY()
    float FrameRateLimit = 0.0f;

    /** Overall scalability level: 0 Low, 1 Medium, 2 High, 3 Epic, 4 Cinematic. */
    UPROPERTY()
    int32 QualityPreset = 2;

    /**
     * Player keybinds, action id -> key name (e.g. "ToggleInventory" -> "B").
     * Actions missing from the map keep their default key, so old saves stay valid.
     */
    UPROPERTY()
    TMap<FName, FName> KeyBindings;
};
