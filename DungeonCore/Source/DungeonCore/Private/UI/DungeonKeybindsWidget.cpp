// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/DungeonKeybindsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "Settings/DungeonSettingsSubsystem.h"
#include "Styling/CoreStyle.h"
#include "UI/DungeonKeybindRowWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogDungeonKeybinds, Log, All);

namespace
{
    const FLinearColor SectionHeaderColor(1.0f, 0.80f, 0.40f, 1.0f);
}

void UDungeonKeybindsWidget::NativeConstruct()
{
    Super::NativeConstruct();

    SetIsFocusable(true);
    SetVisibility(ESlateVisibility::Visible);

    if (Btn_ResetDefaults)
    {
        Btn_ResetDefaults->OnClicked.AddUniqueDynamic(this, &UDungeonKeybindsWidget::HandleResetClicked);
    }
    if (Btn_Back)
    {
        Btn_Back->OnClicked.AddUniqueDynamic(this, &UDungeonKeybindsWidget::HandleBackClicked);
    }
    if (UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        Settings->OnKeyBindingsChanged.AddUniqueDynamic(this, &UDungeonKeybindsWidget::HandleKeybindingsChanged);
    }

    RefreshRows();
    UE_LOG(LogDungeonKeybinds, Log, TEXT("Keybinds popup opened with %d actions."), Rows.Num());
}

void UDungeonKeybindsWidget::NativeDestruct()
{
    if (UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        Settings->OnKeyBindingsChanged.RemoveDynamic(this, &UDungeonKeybindsWidget::HandleKeybindingsChanged);
    }

    if (bCapturing)
    {
        bCapturing = false;
        ApplyCaptureInputMode(false);
    }

    Super::NativeDestruct();
}

void UDungeonKeybindsWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (bCapturing)
    {
        PollPlayerControllerKeys();
    }

    // The Settings overlay is hidden (Esc / HUD toggle) rather than destroyed: close with it.
    if (UPanelWidget* ParentPanel = GetParent())
    {
        if (UUserWidget* Host = ParentPanel->GetTypedOuter<UUserWidget>())
        {
            if (Host != this && Host->GetVisibility() == ESlateVisibility::Collapsed)
            {
                ClosePopup();
            }
        }
    }
}

void UDungeonKeybindsWidget::RefreshRows()
{
    Rows.Reset();
    if (!ActionList)
    {
        return;
    }
    ActionList->ClearChildren();

    UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this);
    if (!Settings)
    {
        return;
    }

    FText LastSection;
    for (const EDungeonInputAction Action : Settings->GetBindableActions())
    {
        const FText Section = Settings->GetActionSection(Action);
        if (!Section.EqualTo(LastSection))
        {
            AddSectionHeader(Section);
            LastSection = Section;
        }

        UDungeonKeybindRowWidget* Row = RowWidgetClass
            ? CreateWidget<UDungeonKeybindRowWidget>(GetOwningPlayer(), RowWidgetClass)
            : nullptr;
        if (!Row)
        {
            UE_LOG(LogDungeonKeybinds, Warning, TEXT("Keybinds popup has no RowWidgetClass set; rows cannot be built."));
            break;
        }

        Row->SetupRow(Action, this);
        if (UScrollBoxSlot* RowSlot = Cast<UScrollBoxSlot>(ActionList->AddChild(Row)))
        {
            RowSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 2.0f));
        }
        Rows.Add(Row);
    }

    UpdateStatusText();
}

void UDungeonKeybindsWidget::AddSectionHeader(const FText& Title)
{
    if (!ActionList || Title.IsEmpty())
    {
        return;
    }

    UTextBlock* Header = NewObject<UTextBlock>(this);
    if (!Header)
    {
        return;
    }

    Header->SetText(Title);
    Header->SetColorAndOpacity(FSlateColor(SectionHeaderColor));
    Header->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 13));

    if (UScrollBoxSlot* HeaderSlot = Cast<UScrollBoxSlot>(ActionList->AddChild(Header)))
    {
        HeaderSlot->SetPadding(FMargin(2.0f, 10.0f, 2.0f, 4.0f));
    }
}

void UDungeonKeybindsWidget::BeginCapture(const EDungeonInputAction Action)
{
    CapturedAction = Action;
    bCapturing = true;
    ApplyCaptureInputMode(true);
    RefreshRows();

    if (const UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        UE_LOG(LogDungeonKeybinds, Log, TEXT("Keybind capture started for %s (%s)."), *UEnum::GetValueAsString(Action), *Settings->GetActionLabel(Action).ToString());
    }
}

void UDungeonKeybindsWidget::CancelCapture()
{
    if (!bCapturing)
    {
        return;
    }

    bCapturing = false;
    ApplyCaptureInputMode(false);
    RefreshRows();
    UE_LOG(LogDungeonKeybinds, Log, TEXT("Keybind capture cancelled; bindings unchanged."));
}

void UDungeonKeybindsWidget::ClosePopup()
{
    if (bCapturing)
    {
        CancelCapture();
    }

    UE_LOG(LogDungeonKeybinds, Log, TEXT("Keybinds popup closed."));
    RemoveFromParent();
    OnCloseRequested.Broadcast();
}

void UDungeonKeybindsWidget::ResetToDefaults()
{
    if (bCapturing)
    {
        CancelCapture();
    }

    if (UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        Settings->ResetKeybindingsToDefaults();
    }
    RefreshRows();
}

FReply UDungeonKeybindsWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (!bCapturing)
    {
        return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
    }

    HandleCapturedKey(InKeyEvent.GetKey());
    return FReply::Handled();
}

void UDungeonKeybindsWidget::PollPlayerControllerKeys()
{
    // Keys fed to the PlayerController (the way the rest of the game reads input) never pass
    // through Slate focus, so capture listens there as well while it waits for a key.
    APlayerController* PlayerController = GetOwningPlayer();
    if (!PlayerController)
    {
        return;
    }

    static TArray<FKey> AllKeys;
    if (AllKeys.Num() == 0)
    {
        EKeys::GetAllKeys(AllKeys);
    }

    for (const FKey& Key : AllKeys)
    {
        if (Key == EKeys::AnyKey)
        {
            continue;
        }
        if (PlayerController->WasInputKeyJustPressed(Key))
        {
            if (HandleCapturedKey(Key))
            {
                break;
            }
        }
    }
}

bool UDungeonKeybindsWidget::HandleCapturedKey(const FKey& PressedKey)
{
    if (!bCapturing)
    {
        return false;
    }

    if (PressedKey == EKeys::Escape)
    {
        CancelCapture();
        return true;
    }

    // Modifiers (Shift, Ctrl, Alt) and gamepad face buttons are not bindable: keep waiting.
    if (PressedKey.IsModifierKey() || PressedKey.IsGamepadKey() || PressedKey.IsMouseButton() || !PressedKey.IsValid())
    {
        return false;
    }

    const EDungeonInputAction Action = CapturedAction;
    bCapturing = false;
    if (UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        if (!Settings->RebindAction(Action, PressedKey))
        {
            // Key refused (or already bound to this action): just leave capture mode.
            UE_LOG(LogDungeonKeybinds, Log, TEXT("Key '%s' was not applied to %s."), *PressedKey.GetFName().ToString(), *UEnum::GetValueAsString(Action));
        }
    }

    ApplyCaptureInputMode(false);
    RefreshRows();
    return true;
}

void UDungeonKeybindsWidget::NativeOnFocusLost(const FFocusEvent& InFocusEvent)
{
    if (bCapturing)
    {
        CancelCapture();
    }
    Super::NativeOnFocusLost(InFocusEvent);
}

void UDungeonKeybindsWidget::HandleResetClicked()
{
    ResetToDefaults();
}

void UDungeonKeybindsWidget::HandleBackClicked()
{
    ClosePopup();
}

void UDungeonKeybindsWidget::HandleKeybindingsChanged()
{
    UpdateStatusText();
    for (UDungeonKeybindRowWidget* Row : Rows)
    {
        if (Row)
        {
            Row->RefreshKey();
        }
    }
}

void UDungeonKeybindsWidget::ApplyCaptureInputMode(const bool bCapture)
{
    APlayerController* PlayerController = GetOwningPlayer();
    if (!PlayerController)
    {
        return;
    }

    if (bCapture)
    {
        FInputModeUIOnly Mode;
        Mode.SetWidgetToFocus(TakeWidget());
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerController->SetInputMode(Mode);
        SetKeyboardFocus();
        PlayerController->bShowMouseCursor = true;
    }
    else
    {
        FInputModeGameAndUI Mode;
        Mode.SetWidgetToFocus(TakeWidget());
        Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        Mode.SetHideCursorDuringCapture(false);
        PlayerController->SetInputMode(Mode);
        PlayerController->bShowMouseCursor = true;
    }
}

void UDungeonKeybindsWidget::UpdateStatusText()
{
    if (!Txt_Status)
    {
        return;
    }

    if (bCapturing)
    {
        const UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this);
        const FString ActionName = Settings ? Settings->GetActionLabel(CapturedAction).ToString() : FString();
        Txt_Status->SetText(FText::FromString(FString::Printf(TEXT("Press a key for \"%s\".  Esc cancels."), *ActionName)));
    }
    else
    {
        Txt_Status->SetText(FText::FromString(TEXT("Click a key to rebind it.  A key already in use swaps with the other action.  Esc cancels while capturing.")));
    }
}
