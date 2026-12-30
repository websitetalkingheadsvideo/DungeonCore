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

    /** One rebindable keyboard action: its enum value, factory key, save id, label and section. */
    struct FDungeonKeyActionInfo
    {
        EDungeonInputAction Action;
        FKey DefaultKey;
        const TCHAR* Id;
        const TCHAR* Label;
        const TCHAR* Section;
    };

    /** Canonical table: this order is the order the Keybinds popup lists the actions in. */
    const TArray<FDungeonKeyActionInfo>& GetKeyActionTable()
    {
        static const TArray<FDungeonKeyActionInfo> Table = {
            { EDungeonInputAction::OpenSettings,  EKeys::Escape, TEXT("OpenSettings"),  TEXT("Open / Close Settings"),       TEXT("Interface") },
            { EDungeonInputAction::ToggleInventory, EKeys::I,    TEXT("ToggleInventory"), TEXT("Inventory"),                  TEXT("Interface") },
            { EDungeonInputAction::FollowMonster, EKeys::F,      TEXT("FollowMonster"), TEXT("Follow Selected Monster"),    TEXT("Monster") },
            { EDungeonInputAction::NextMonster,   EKeys::N,      TEXT("NextMonster"),   TEXT("Select Next Monster"),        TEXT("Monster") },
            { EDungeonInputAction::HideOthers,    EKeys::H,      TEXT("HideOthers"),    TEXT("Hide / Show Other Monsters"), TEXT("Monster") },
            { EDungeonInputAction::CenterCamera,  EKeys::C,      TEXT("CenterCamera"),  TEXT("Center Camera"),              TEXT("Camera") },
            { EDungeonInputAction::ToggleCinematic, EKeys::L,    TEXT("ToggleCinematic"), TEXT("Cinematic / Roam View"),    TEXT("Camera") },
            { EDungeonInputAction::RotateLeft,    EKeys::Left,   TEXT("RotateLeft"),    TEXT("Rotate Item / Core Left"),    TEXT("Editing") },
            { EDungeonInputAction::RotateRight,   EKeys::Right,  TEXT("RotateRight"),   TEXT("Rotate Item / Core Right"),   TEXT("Editing") },
            { EDungeonInputAction::PanForward,    EKeys::W,      TEXT("PanForward"),    TEXT("Pan Camera Forward"),         TEXT("Camera") },
            { EDungeonInputAction::PanBack,       EKeys::S,      TEXT("PanBack"),       TEXT("Pan Camera Back"),            TEXT("Camera") },
            { EDungeonInputAction::PanLeft,       EKeys::A,      TEXT("PanLeft"),       TEXT("Pan Camera Left"),            TEXT("Camera") },
            { EDungeonInputAction::PanRight,      EKeys::D,      TEXT("PanRight"),      TEXT("Pan Camera Right"),           TEXT("Camera") },
            { EDungeonInputAction::TurnLeft,      EKeys::Q,      TEXT("TurnLeft"),      TEXT("Rotate Camera Left"),         TEXT("Camera") },
            { EDungeonInputAction::TurnRight,     EKeys::E,      TEXT("TurnRight"),     TEXT("Rotate Camera Right"),        TEXT("Camera") },
        };
        return Table;
    }

    const FDungeonKeyActionInfo* FindKeyActionInfo(const EDungeonInputAction Action)
    {
        for (const FDungeonKeyActionInfo& Info : GetKeyActionTable())
        {
            if (Info.Action == Action)
            {
                return &Info;
            }
        }
        return nullptr;
    }

    FName KeyActionId(const EDungeonInputAction Action)
    {
        const FDungeonKeyActionInfo* Info = FindKeyActionInfo(Action);
        return FName(Info ? Info->Id : TEXT(""));
    }

    /** Only plain keyboard keys can be bound: no mouse, gamepad, touch or modifier keys. */
    bool IsKeyboardBindableKey(const FKey& Key)
    {
        return Key.IsValid() && Key != EKeys::AnyKey && !Key.IsMouseButton() && !Key.IsGamepadKey() && !Key.IsTouch() && !Key.IsModifierKey();
    }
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
        TEXT("Settings subsystem ready (volume %.2f, labels %d, window %d, quality %d, %d keybinds)."),
        MasterVolume, bShowItemLabels ? 1 : 0, WindowModeIndex, QualityPreset, GetKeyActionTable().Num());
    UE_LOG(LogDungeonSettings, Log, TEXT("Active keybinds: %s"), *DescribeKeybindings());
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

UDungeonSettingsSubsystem* UDungeonSettingsSubsystem::Get(const UObject* WorldContextObject)
{
    if (!WorldContextObject)
    {
        return nullptr;
    }
    const UWorld* World = WorldContextObject->GetWorld();
    if (!World)
    {
        return nullptr;
    }
    const UGameInstance* GameInstance = World->GetGameInstance();
    return GameInstance ? GameInstance->GetSubsystem<UDungeonSettingsSubsystem>() : nullptr;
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

void UDungeonSettingsSubsystem::SetMusicVolume(const float InVolume)
{
    MusicVolume = FMath::Clamp(InVolume, 0.0f, 1.0f);
    SaveSettings();
    OnSettingsChanged.Broadcast();
}

void UDungeonSettingsSubsystem::SetEffectsVolume(const float InVolume)
{
    EffectsVolume = FMath::Clamp(InVolume, 0.0f, 1.0f);
    SaveSettings();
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
// Keybinds
// ---------------------------------------------------------------------------

TArray<EDungeonInputAction> UDungeonSettingsSubsystem::GetBindableActions() const
{
    TArray<EDungeonInputAction> Actions;
    for (const FDungeonKeyActionInfo& Info : GetKeyActionTable())
    {
        Actions.Add(Info.Action);
    }
    return Actions;
}

FText UDungeonSettingsSubsystem::GetActionLabel(const EDungeonInputAction Action) const
{
    const FDungeonKeyActionInfo* Info = FindKeyActionInfo(Action);
    return FText::FromString(Info ? Info->Label : TEXT("Unknown Action"));
}

FText UDungeonSettingsSubsystem::GetActionSection(const EDungeonInputAction Action) const
{
    const FDungeonKeyActionInfo* Info = FindKeyActionInfo(Action);
    return FText::FromString(Info ? Info->Section : TEXT(""));
}

FKey UDungeonSettingsSubsystem::GetKeyForAction(const EDungeonInputAction Action) const
{
    if (const FKey* Bound = Keybindings.Find(KeyActionId(Action)))
    {
        return *Bound;
    }
    const FDungeonKeyActionInfo* Info = FindKeyActionInfo(Action);
    return Info ? Info->DefaultKey : FKey();
}

FKey UDungeonSettingsSubsystem::GetDefaultKeyForAction(const EDungeonInputAction Action) const
{
    const FDungeonKeyActionInfo* Info = FindKeyActionInfo(Action);
    return Info ? Info->DefaultKey : FKey();
}

FText UDungeonSettingsSubsystem::GetKeyDisplayName(const FKey Key) const
{
    if (!Key.IsValid())
    {
        return FText::FromString(TEXT("Unbound"));
    }
    return Key.GetDisplayName();
}

bool UDungeonSettingsSubsystem::IsDefaultBinding(const EDungeonInputAction Action) const
{
    const FDungeonKeyActionInfo* Info = FindKeyActionInfo(Action);
    return Info && GetKeyForAction(Action) == Info->DefaultKey;
}

bool UDungeonSettingsSubsystem::FindActionForKey(const EDungeonInputAction Excluding, const FKey Key, EDungeonInputAction& OutAction) const
{
    OutAction = Excluding;
    if (!Key.IsValid())
    {
        return false;
    }

    for (const FDungeonKeyActionInfo& Info : GetKeyActionTable())
    {
        if (Info.Action != Excluding && GetKeyForAction(Info.Action) == Key)
        {
            OutAction = Info.Action;
            return true;
        }
    }
    return false;
}

void UDungeonSettingsSubsystem::ApplyDefaultKeybindings()
{
    Keybindings.Reset();
    for (const FDungeonKeyActionInfo& Info : GetKeyActionTable())
    {
        Keybindings.Add(FName(Info.Id), Info.DefaultKey);
    }
}

void UDungeonSettingsSubsystem::AssignKey(const EDungeonInputAction Action, const FKey& Key, EDungeonInputAction* OutSwappedAction)
{
    if (OutSwappedAction)
    {
        *OutSwappedAction = Action;
    }

    if (!FindKeyActionInfo(Action) || !Key.IsValid())
    {
        return;
    }

    const FKey OldKey = GetKeyForAction(Action);
    EDungeonInputAction Holder = Action;
    if (FindActionForKey(Action, Key, Holder) && Holder != Action)
    {
        // Swap: the action that held the wanted key takes this action's old key.
        Keybindings.Add(KeyActionId(Holder), OldKey);
        if (OutSwappedAction)
        {
            *OutSwappedAction = Holder;
        }
    }
    Keybindings.Add(KeyActionId(Action), Key);
}

void UDungeonSettingsSubsystem::LoadKeybindingsFromSave()
{
    ApplyDefaultKeybindings();
    if (!CachedSettings)
    {
        return;
    }

    for (const FDungeonKeyActionInfo& Info : GetKeyActionTable())
    {
        const FName* SavedKeyName = CachedSettings->KeyBindings.Find(FName(Info.Id));
        if (!SavedKeyName)
        {
            continue;
        }

        const FKey SavedKey(*SavedKeyName);
        if (!IsKeyboardBindableKey(SavedKey) || SavedKey == EKeys::Escape)
        {
            UE_LOG(LogDungeonSettings, Warning, TEXT("Saved keybind for %s ('%s') cannot be bound; keeping its default."),
                Info.Id, *SavedKeyName->ToString());
            continue;
        }

        AssignKey(Info.Action, SavedKey);
    }

    UE_LOG(LogDungeonSettings, Log, TEXT("Keybinds loaded from slot '%s': %s"), *SettingsSlotName, *DescribeKeybindings());
}

void UDungeonSettingsSubsystem::WriteKeybindingsToSave()
{
    if (!CachedSettings)
    {
        return;
    }

    CachedSettings->KeyBindings.Reset();
    for (const FDungeonKeyActionInfo& Info : GetKeyActionTable())
    {
        CachedSettings->KeyBindings.Add(FName(Info.Id), GetKeyForAction(Info.Action).GetFName());
    }
}

bool UDungeonSettingsSubsystem::RebindAction(const EDungeonInputAction Action, const FKey NewKey)
{
    const FDungeonKeyActionInfo* Info = FindKeyActionInfo(Action);
    if (!Info)
    {
        UE_LOG(LogDungeonSettings, Warning, TEXT("Rebind ignored: unknown action %d."), static_cast<int32>(Action));
        return false;
    }

    if (!IsKeyboardBindableKey(NewKey) || NewKey == EKeys::Escape)
    {
        UE_LOG(LogDungeonSettings, Warning, TEXT("Rebind %s refused key '%s': only keyboard keys can be bound and Esc cancels."),
            Info->Id, *NewKey.GetFName().ToString());
        return false;
    }

    if (GetKeyForAction(Action) == NewKey)
    {
        UE_LOG(LogDungeonSettings, Log, TEXT("Rebind %s: already bound to %s."), Info->Label, *GetKeyDisplayName(NewKey).ToString());
        return false;
    }

    const FKey OldKey = GetKeyForAction(Action);

    // Escape is the popup's cancel key and may never end up bound to an action, so a swap with
    // the Settings action (the only one that can hold Escape) is refused: pick an unused key.
    if (OldKey == EKeys::Escape)
    {
        EDungeonInputAction Holder = Action;
        if (FindActionForKey(Action, NewKey, Holder) && Holder != Action)
        {
            const FDungeonKeyActionInfo* HolderInfo = FindKeyActionInfo(Holder);
            UE_LOG(LogDungeonSettings, Warning,
                TEXT("Rebind %s refused key '%s': %s already uses it and moving the Settings key would give Escape away."),
                Info->Id, *GetKeyDisplayName(NewKey).ToString(), HolderInfo ? HolderInfo->Id : TEXT("another action"));
            return false;
        }
    }

    EDungeonInputAction Swapped = Action;
    AssignKey(Action, NewKey, &Swapped);

    if (Swapped != Action)
    {
        const FDungeonKeyActionInfo* SwappedInfo = FindKeyActionInfo(Swapped);
        UE_LOG(LogDungeonSettings, Log, TEXT("Keybind %s: %s -> %s (swapped with %s, which now uses %s)."),
            Info->Id,
            *GetKeyDisplayName(OldKey).ToString(),
            *GetKeyDisplayName(NewKey).ToString(),
            SwappedInfo ? SwappedInfo->Id : TEXT("?"),
            *GetKeyDisplayName(GetKeyForAction(Swapped)).ToString());
    }
    else
    {
        UE_LOG(LogDungeonSettings, Log, TEXT("Keybind %s: %s -> %s."),
            Info->Id, *GetKeyDisplayName(OldKey).ToString(), *GetKeyDisplayName(NewKey).ToString());
    }

    SaveSettings();
    OnKeyBindingsChanged.Broadcast();
    return true;
}

void UDungeonSettingsSubsystem::ResetKeybindingsToDefaults()
{
    ApplyDefaultKeybindings();
    SaveSettings();
    OnKeyBindingsChanged.Broadcast();
    UE_LOG(LogDungeonSettings, Log, TEXT("Keybinds reset to defaults: %s"), *DescribeKeybindings());
}

FString UDungeonSettingsSubsystem::DescribeKeybindings() const
{
    FString Summary;
    for (const FDungeonKeyActionInfo& Info : GetKeyActionTable())
    {
        if (!Summary.IsEmpty())
        {
            Summary += TEXT(", ");
        }
        Summary += FString::Printf(TEXT("%s=%s"), Info.Id, *GetKeyDisplayName(GetKeyForAction(Info.Action)).ToString());
    }
    return Summary;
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
        MusicVolume = FMath::Clamp(CachedSettings->MusicVolume, 0.0f, 1.0f);
        EffectsVolume = FMath::Clamp(CachedSettings->EffectsVolume, 0.0f, 1.0f);
        bShowItemLabels = CachedSettings->bShowItemLabels;
        WindowModeIndex = FMath::Clamp(CachedSettings->WindowModeIndex, 0, 2);
        ResolutionX = CachedSettings->ResolutionX;
        ResolutionY = CachedSettings->ResolutionY;
        bVSync = CachedSettings->bVSync;
        FrameRateLimit = CachedSettings->FrameRateLimit;
        QualityPreset = FMath::Clamp(CachedSettings->QualityPreset, 0, 4);
        LoadKeybindingsFromSave();

        UE_LOG(LogDungeonSettings, Log, TEXT("Settings loaded from slot '%s'."), *SettingsSlotName);
    }
    else
    {
        // First run: mirror what the engine is already doing so the panel is truthful.
        ReadFromGameUserSettings();
        ApplyDefaultKeybindings();
        UE_LOG(LogDungeonSettings, Log, TEXT("No settings slot yet; seeded from current engine state."));
    }

    ApplyVideo();
    ApplyAudio();
    OnSettingsChanged.Broadcast();
    OnKeyBindingsChanged.Broadcast();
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
    CachedSettings->MusicVolume = MusicVolume;
    CachedSettings->EffectsVolume = EffectsVolume;
    CachedSettings->bShowItemLabels = bShowItemLabels;
    CachedSettings->WindowModeIndex = WindowModeIndex;
    CachedSettings->ResolutionX = ResolutionX;
    CachedSettings->ResolutionY = ResolutionY;
    CachedSettings->bVSync = bVSync;
    CachedSettings->FrameRateLimit = FrameRateLimit;
    CachedSettings->QualityPreset = QualityPreset;
    WriteKeybindingsToSave();

    const bool bSaved = UGameplayStatics::SaveGameToSlot(CachedSettings, SettingsSlotName, SettingsUserIndex);
    UE_LOG(LogDungeonSettings, Log, TEXT("Settings save to slot '%s': %s."),
        *SettingsSlotName, bSaved ? TEXT("succeeded") : TEXT("FAILED"));
}

void UDungeonSettingsSubsystem::ResetToDefaults()
{
    MasterVolume = 1.0f;
    MusicVolume = 1.0f;
    EffectsVolume = 1.0f;
    bShowItemLabels = true;
    bVSync = true;
    FrameRateLimit = 0.0f;
    QualityPreset = 2;
    ApplyDefaultKeybindings();

    // Window mode and resolution keep the live values: "default" there is whatever the display is.
    ReadFromGameUserSettings();

    ApplyAll();
    SaveSettings();
    OnKeyBindingsChanged.Broadcast();

    UE_LOG(LogDungeonSettings, Log, TEXT("Settings reset to defaults. Keybinds: %s"), *DescribeKeybindings());
}
