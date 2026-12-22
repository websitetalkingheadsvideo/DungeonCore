// Copyright Epic Games, Inc. All Rights Reserved.

#include "Settings/DungeonSettingsSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Settings/DungeonSettingsSaveGame.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

DEFINE_LOG_CATEGORY_STATIC(LogDungeonSettings, Log, All);

namespace
{
    /** Path of the engine sound class every unassigned SoundWave ends up on. */
    const TCHAR* MasterSoundClassPath = TEXT("/Engine/EngineSounds/Master.Master");
}

const FString UDungeonSettingsSubsystem::SettingsSlotName = TEXT("DungeonSettings");

void UDungeonSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // A runtime mix is enough: the only override is on the Master sound class.
    RuntimeSoundMix = NewObject<USoundMix>(this, TEXT("DungeonRuntimeSoundMix"));
    if (RuntimeSoundMix)
    {
        RuntimeSoundMix->Duration = -1.0f;
        RuntimeSoundMix->bApplyEQ = false;
    }

    // The game instance exists before the first world, so re-apply audio per world.
    FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &UDungeonSettingsSubsystem::HandleWorldInitializedActors);

    LoadSettings();

    UE_LOG(LogDungeonSettings, Log,
        TEXT("Settings subsystem ready (volume %.2f, labels %d, window %d, quality %d)."),
        MasterVolume, bShowItemLabels ? 1 : 0, WindowModeIndex, QualityPreset);
}

void UDungeonSettingsSubsystem::Deinitialize()
{
    FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);

    if (USoundClass* MasterClass = LoadObject<USoundClass>(nullptr, MasterSoundClassPath))
    {
        if (RuntimeSoundMix)
        {
            if (UWorld* World = GetWorld())
            {
                UGameplayStatics::ClearSoundMixClassOverride(World, RuntimeSoundMix, MasterClass, 0.05f);
            }
        }
    }

    RuntimeSoundMix = nullptr;
    CachedSettings = nullptr;

    Super::Deinitialize();
}

void UDungeonSettingsSubsystem::HandleWorldInitializedActors(const FActorsInitializedParams& Params)
{
    UWorld* World = Params.World;
    if (!World || !World->IsGameWorld())
    {
        return;
    }

    if (World->GetGameInstance() != GetGameInstance())
    {
        return;
    }

    // Audio devices are per-world, so the Master override has to be pushed again here.
    ApplyAudio();
}

// ---------------------------------------------------------------------------
// Master volume
// ---------------------------------------------------------------------------

void UDungeonSettingsSubsystem::SetMasterVolume(const float InVolume)
{
    MasterVolume = FMath::Clamp(InVolume, 0.0f, 1.0f);
    ApplyAudio();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::ApplyAudio()
{
    if (!RuntimeSoundMix)
    {
        return;
    }

    USoundClass* MasterClass = LoadObject<USoundClass>(nullptr, MasterSoundClassPath);
    if (!MasterClass)
    {
        UE_LOG(LogDungeonSettings, Warning, TEXT("Master sound class %s is missing; volume will not apply."), MasterSoundClassPath);
        return;
    }

    UObject* WorldContext = GetGameInstance();
    if (!WorldContext || !WorldContext->GetWorld())
    {
        // No world yet: HandleWorldInitializedActors re-applies once one exists.
        return;
    }

    // SetSoundMixClassOverride pushes the mix itself, so no separate push is needed.
    UGameplayStatics::SetSoundMixClassOverride(WorldContext, RuntimeSoundMix, MasterClass, MasterVolume, 1.0f, 0.1f, true);

    UE_LOG(LogDungeonSettings, Verbose, TEXT("Master volume applied: %.2f"), MasterVolume);
}

// ---------------------------------------------------------------------------
// Item labels
// ---------------------------------------------------------------------------

void UDungeonSettingsSubsystem::SetShowItemLabels(const bool bShow)
{
    bShowItemLabels = bShow;
    OnSettingsChanged.Broadcast();
    UE_LOG(LogDungeonSettings, Log, TEXT("Item labels %s."), bShowItemLabels ? TEXT("shown") : TEXT("hidden"));
}

// ---------------------------------------------------------------------------
// Video
// ---------------------------------------------------------------------------

void UDungeonSettingsSubsystem::SetWindowModeIndex(const int32 InIndex)
{
    WindowModeIndex = FMath::Clamp(InIndex, 0, 2);
    ApplyVideo();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::SetVSync(const bool bEnabled)
{
    bVSync = bEnabled;
    ApplyVideo();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::SetFrameRateLimit(const float Limit)
{
    FrameRateLimit = FMath::Max(0.0f, Limit);
    ApplyVideo();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::SetQualityPreset(const int32 Preset)
{
    QualityPreset = FMath::Clamp(Preset, 0, 4);
    ApplyVideo();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::SetResolution(const int32 Width, const int32 Height)
{
    ResolutionX = FMath::Max(320, Width);
    ResolutionY = FMath::Max(240, Height);
    ApplyVideo();
    OnSettingsChanged.Broadcast();
}

TArray<FIntPoint> UDungeonSettingsSubsystem::GetAvailableResolutions() const
{
    TArray<FIntPoint> Resolutions;
    if (!UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions))
    {
        Resolutions.Reset();
    }

    if (Resolutions.Num() == 0)
    {
        // Headless or a display that reports nothing: fall back to the common ladder.
        Resolutions = {
            FIntPoint(1280, 720), FIntPoint(1600, 900), FIntPoint(1920, 1080),
            FIntPoint(2560, 1440), FIntPoint(3840, 2160)
        };
    }

    // Keep the current resolution selectable even when the display does not list it.
    const FIntPoint Current(ResolutionX, ResolutionY);
    if (!Resolutions.Contains(Current))
    {
        Resolutions.Add(Current);
        Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B)
        {
            return (A.X * A.Y) < (B.X * B.Y);
        });
    }

    return Resolutions;
}

void UDungeonSettingsSubsystem::ApplyVideo()
{
    UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings();
    if (!GameUserSettings)
    {
        UE_LOG(LogDungeonSettings, Warning, TEXT("UGameUserSettings unavailable; video settings were not applied."));
        return;
    }

    GameUserSettings->SetVSyncEnabled(bVSync);
    GameUserSettings->SetFrameRateLimit(FrameRateLimit);
    GameUserSettings->SetOverallScalabilityLevel(QualityPreset);

    const EWindowMode::Type DesiredMode = static_cast<EWindowMode::Type>(FMath::Clamp(WindowModeIndex, 0, 2));
    if (GameUserSettings->GetFullscreenMode() != DesiredMode)
    {
        GameUserSettings->SetFullscreenMode(DesiredMode);
    }

    const FIntPoint DesiredResolution(ResolutionX, ResolutionY);
    if (GameUserSettings->GetScreenResolution() != DesiredResolution)
    {
        GameUserSettings->SetScreenResolution(DesiredResolution);
    }

    GameUserSettings->ApplySettings(false);
    GameUserSettings->SaveSettings();

    UE_LOG(LogDungeonSettings, Log,
        TEXT("Video applied: window %d, resolution %dx%d, vsync %d, fps cap %.0f, quality %d."),
        WindowModeIndex, ResolutionX, ResolutionY, bVSync ? 1 : 0, FrameRateLimit, QualityPreset);
}

void UDungeonSettingsSubsystem::ReadFromGameUserSettings()
{
    UGameUserSettings* GameUserSettings = UGameUserSettings::GetGameUserSettings();
    if (!GameUserSettings)
    {
        return;
    }

    WindowModeIndex = FMath::Clamp(static_cast<int32>(GameUserSettings->GetFullscreenMode()), 0, 2);

    const FIntPoint CurrentResolution = GameUserSettings->GetScreenResolution();
    if (CurrentResolution.X > 0 && CurrentResolution.Y > 0)
    {
        ResolutionX = CurrentResolution.X;
        ResolutionY = CurrentResolution.Y;
    }

    bVSync = GameUserSettings->IsVSyncEnabled();
    FrameRateLimit = GameUserSettings->GetFrameRateLimit();

    const int32 LiveQuality = GameUserSettings->GetOverallScalabilityLevel();
    QualityPreset = LiveQuality >= 0 ? FMath::Clamp(LiveQuality, 0, 4) : 2;
}

// ---------------------------------------------------------------------------
// Persistence
// ---------------------------------------------------------------------------

void UDungeonSettingsSubsystem::ApplyAll()
{
    ApplyVideo();
    ApplyAudio();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::LoadSettings()
{
    if (UGameplayStatics::DoesSaveGameExist(SettingsSlotName, SettingsUserIndex))
    {
        CachedSettings = Cast<UDungeonSettingsSaveGame>(
            UGameplayStatics::LoadGameFromSlot(SettingsSlotName, SettingsUserIndex));
    }

    if (CachedSettings)
    {
        MasterVolume = FMath::Clamp(CachedSettings->MasterVolume, 0.0f, 1.0f);
        bShowItemLabels = CachedSettings->bShowItemLabels;
        WindowModeIndex = FMath::Clamp(CachedSettings->WindowModeIndex, 0, 2);
        ResolutionX = CachedSettings->ResolutionX;
        ResolutionY = CachedSettings->ResolutionY;
        bVSync = CachedSettings->bVSync;
        FrameRateLimit = CachedSettings->FrameRateLimit;
        QualityPreset = FMath::Clamp(CachedSettings->QualityPreset, 0, 4);

        UE_LOG(LogDungeonSettings, Log, TEXT("Settings loaded from slot '%s'."), *SettingsSlotName);
    }
    else
    {
        // First run: mirror what the engine is already doing so the panel is truthful.
        ReadFromGameUserSettings();
        UE_LOG(LogDungeonSettings, Log, TEXT("No settings slot yet; seeded from current engine state."));
    }

    ApplyVideo();
    ApplyAudio();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::SaveSettings()
{
    if (!CachedSettings)
    {
        CachedSettings = NewObject<UDungeonSettingsSaveGame>(this, TEXT("DungeonSettingsPayload"));
    }

    if (!CachedSettings)
    {
        UE_LOG(LogDungeonSettings, Error, TEXT("Could not allocate the settings payload; nothing saved."));
        return;
    }

    CachedSettings->MasterVolume = MasterVolume;
    CachedSettings->bShowItemLabels = bShowItemLabels;
    CachedSettings->WindowModeIndex = WindowModeIndex;
    CachedSettings->ResolutionX = ResolutionX;
    CachedSettings->ResolutionY = ResolutionY;
    CachedSettings->bVSync = bVSync;
    CachedSettings->FrameRateLimit = FrameRateLimit;
    CachedSettings->QualityPreset = QualityPreset;

    const bool bSaved = UGameplayStatics::SaveGameToSlot(CachedSettings, SettingsSlotName, SettingsUserIndex);
    UE_LOG(LogDungeonSettings, Log, TEXT("Settings save to slot '%s': %s."),
        *SettingsSlotName, bSaved ? TEXT("succeeded") : TEXT("FAILED"));
}

void UDungeonSettingsSubsystem::ResetToDefaults()
{
    MasterVolume = 1.0f;
    bShowItemLabels = true;
    bVSync = true;
    FrameRateLimit = 0.0f;
    QualityPreset = 2;

    // Window mode and resolution keep the live values: "default" there is whatever the display is.
    ReadFromGameUserSettings();

    ApplyAll();
    SaveSettings();

    UE_LOG(LogDungeonSettings, Log, TEXT("Settings reset to defaults."));
}
