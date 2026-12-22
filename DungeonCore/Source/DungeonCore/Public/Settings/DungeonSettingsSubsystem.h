// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DungeonSettingsSubsystem.generated.h"

class USoundMix;
class UDungeonSettingsSaveGame;
struct FActorsInitializedParams;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDungeonSettingsChanged);

/**
 * Single owner of player settings for the dungeon.
 *
 * Lives on the game instance so the values exist before BP_DungeonGrid spawns and survive
 * level travel. Video is delegated to UGameUserSettings; master volume is a runtime
 * USoundMix overriding the engine Master sound class (every project SoundWave leaves
 * SoundClassObject empty, so per-category mixes would be silent no-ops).
 */
UCLASS()
class DUNGEONCORE_API UDungeonSettingsSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // ---- Master volume -------------------------------------------------

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    float GetMasterVolume() const { return MasterVolume; }

    /** Applies immediately and notifies listeners. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetMasterVolume(const float InVolume);

    // ---- Item labels ---------------------------------------------------

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    bool GetShowItemLabels() const { return bShowItemLabels; }

    /** Notifies listeners; BP_DungeonGrid hides/shows the world labels from the new value. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetShowItemLabels(const bool bShow);

    // ---- Video ---------------------------------------------------------

    /** 0 = Fullscreen, 1 = WindowedFullscreen, 2 = Windowed. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    int32 GetWindowModeIndex() const { return WindowModeIndex; }

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetWindowModeIndex(const int32 InIndex);

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    bool GetVSync() const { return bVSync; }

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetVSync(const bool bEnabled);

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    float GetFrameRateLimit() const { return FrameRateLimit; }

    /** 0 disables the cap. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetFrameRateLimit(const float Limit);

    /** Overall scalability level: 0 Low, 1 Medium, 2 High, 3 Epic, 4 Cinematic. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    int32 GetQualityPreset() const { return QualityPreset; }

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetQualityPreset(const int32 Preset);

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    FIntPoint GetResolution() const { return FIntPoint(ResolutionX, ResolutionY); }

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetResolution(const int32 Width, const int32 Height);

    /** Resolutions the display supports, for the Video tab's picker. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    TArray<FIntPoint> GetAvailableResolutions() const;

    // ---- Bulk operations -----------------------------------------------

    /** Pushes every cached value into the engine (video + audio) and notifies listeners. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void ApplyAll();

    /** Reads the "DungeonSettings" slot, falling back to the current engine state on first run. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void LoadSettings();

    /** Writes the cached values to the "DungeonSettings" slot. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SaveSettings();

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void ResetToDefaults();

    /** Fires whenever any value changes or is re-applied; UI and gameplay listen to this. */
    UPROPERTY(BlueprintAssignable, Category = "Dungeon|Settings")
    FDungeonSettingsChanged OnSettingsChanged;

protected:
    /** Applies the master volume to the engine Master sound class in the current world. */
    void ApplyAudio();

    /** Pushes the cached video values into UGameUserSettings and saves them. */
    void ApplyVideo();

    /** Seeds the cache from the live engine state, used when no save slot exists yet. */
    void ReadFromGameUserSettings();

    /** Re-applies audio for each new game world: the audio device is per-world. */
    void HandleWorldInitializedActors(const FActorsInitializedParams& Params);

    /** Runtime mix used to attenuate the Master sound class. Kept referenced so it is not GC'd. */
    UPROPERTY(Transient)
    TObjectPtr<USoundMix> RuntimeSoundMix = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UDungeonSettingsSaveGame> CachedSettings = nullptr;

    UPROPERTY(Transient)
    float MasterVolume = 1.0f;

    UPROPERTY(Transient)
    bool bShowItemLabels = true;

    UPROPERTY(Transient)
    int32 WindowModeIndex = 1;

    UPROPERTY(Transient)
    int32 ResolutionX = 1920;

    UPROPERTY(Transient)
    int32 ResolutionY = 1080;

    UPROPERTY(Transient)
    bool bVSync = true;

    UPROPERTY(Transient)
    float FrameRateLimit = 0.0f;

    UPROPERTY(Transient)
    int32 QualityPreset = 2;

    /** Settings save slot name. */
    static const FString SettingsSlotName;

    /** Save-game user index; 0 is the default local player slot. */
    static constexpr int32 SettingsUserIndex = 0;
};
