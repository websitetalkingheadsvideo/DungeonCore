// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Settings/DungeonInputAction.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DungeonSettingsSubsystem.generated.h"

class USoundMix;
class UDungeonSettingsSaveGame;
struct FActorsInitializedParams;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDungeonSettingsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDungeonKeyBindingsChanged);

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

    /** Convenience accessor for widgets and actors: resolves the game-instance subsystem. */
    static UDungeonSettingsSubsystem* Get(const UObject* WorldContextObject);

    // ---- Master volume -------------------------------------------------

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    float GetMasterVolume() const { return MasterVolume; }

    /** Applies immediately and notifies listeners. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetMasterVolume(const float InVolume);

    // ---- Music and effects volume --------------------------------------

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    float GetMusicVolume() const { return MusicVolume; }

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetMusicVolume(const float InVolume);

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings")
    float GetEffectsVolume() const { return EffectsVolume; }

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings")
    void SetEffectsVolume(const float InVolume);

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

    // ---- Keybinds ------------------------------------------------------

    /** Every action the Keybinds popup lists, in display order. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    TArray<EDungeonInputAction> GetBindableActions() const;

    /** Human-readable action name, e.g. "Follow Selected Monster". */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FText GetActionLabel(EDungeonInputAction Action) const;

    /** Section header the action is grouped under in the popup (Interface, Monster, Camera, Editing). */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FText GetActionSection(EDungeonInputAction Action) const;

    /** Current key bound to the action (the default key when the player never changed it). */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FKey GetKeyForAction(EDungeonInputAction Action) const;

    /** Factory key for the action, as shipped. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FKey GetDefaultKeyForAction(EDungeonInputAction Action) const;

    /** Key name ready for the popup, e.g. "Escape", "I", "Left". */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FText GetKeyDisplayName(FKey Key) const;

    /** True when the action still uses its default key and no other action took it. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    bool IsDefaultBinding(EDungeonInputAction Action) const;

    /** Returns the action currently bound to Key, optionally excluding one action. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    bool FindActionForKey(EDungeonInputAction Excluding, FKey Key, EDungeonInputAction& OutAction) const;

    /**
     * Binds NewKey to Action and saves. When another action already holds NewKey the two swap
     * keys, so every rebindable action always keeps a distinct key. Esc, mouse buttons and
     * gamepad buttons are refused (Esc is the popup's cancel key). Returns true when the
     * binding changed.
     */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    bool RebindAction(EDungeonInputAction Action, FKey NewKey);

    /** Puts every action back on its factory key, saves and notifies listeners. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void ResetKeybindingsToDefaults();

    /** One-line summary of every binding, for logs and debug output. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FString DescribeKeybindings() const;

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

    /** Fires whenever a key binding changes or keybinds are reset. */
    UPROPERTY(BlueprintAssignable, Category = "Dungeon|Settings|Keybinds")
    FDungeonKeyBindingsChanged OnKeyBindingsChanged;

protected:
    /** Applies the master volume to the engine Master sound class in the current world. */
    void ApplyAudio();

    /** Pushes the cached video values into UGameUserSettings and saves them. */
    void ApplyVideo();

    /** Seeds the cache from the live engine state, used when no save slot exists yet. */
    void ReadFromGameUserSettings();

    /** Re-applies audio for each new game world: the audio device is per-world. */
    void HandleWorldInitializedActors(const FActorsInitializedParams& Params);

    /** Puts every action back on its factory key without saving or notifying. */
    void ApplyDefaultKeybindings();

    /** Binds Action to Key, swapping with whichever action held Key. Reports the swap. */
    void AssignKey(EDungeonInputAction Action, const FKey& Key, EDungeonInputAction* OutSwappedAction = nullptr);

    /** Rebuilds the live table from the saved map, falling back to defaults for missing entries. */
    void LoadKeybindingsFromSave();

    /** Copies the live table into the save payload. */
    void WriteKeybindingsToSave();

    /** Runtime mix used to attenuate the Master sound class. Kept referenced so it is not GC'd. */
    UPROPERTY(Transient)
    TObjectPtr<USoundMix> RuntimeSoundMix = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UDungeonSettingsSaveGame> CachedSettings = nullptr;

    UPROPERTY(Transient)
    float MasterVolume = 1.0f;

    UPROPERTY(Transient)
    float MusicVolume = 1.0f;

    UPROPERTY(Transient)
    float EffectsVolume = 1.0f;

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

    /** Live bindings: action id (enum name) -> key. Every action always has an entry. */
    UPROPERTY(Transient)
    TMap<FName, FKey> Keybindings;

    /** Settings save slot name. */
    static const FString SettingsSlotName;

    /** Save-game user index; 0 is the default local player slot. */
    static constexpr int32 SettingsUserIndex = 0;
};
