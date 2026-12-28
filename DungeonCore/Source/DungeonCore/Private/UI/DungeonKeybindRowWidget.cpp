// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/DungeonKeybindRowWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Settings/DungeonSettingsSubsystem.h"
#include "UI/DungeonKeybindsWidget.h"

void UDungeonKeybindRowWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (Btn_Key)
    {
        Btn_Key->OnClicked.AddUniqueDynamic(this, &UDungeonKeybindRowWidget::HandleKeyButtonClicked);
    }
    RefreshKey();
}

void UDungeonKeybindRowWidget::SetupRow(const EDungeonInputAction InAction, UDungeonKeybindsWidget* InOwnerPopup)
{
    Action = InAction;
    OwnerPopup = InOwnerPopup;
    RefreshKey();
}

void UDungeonKeybindRowWidget::RefreshKey()
{
    if (Txt_Action)
    {
        Txt_Action->SetText(GetActionLabel());
    }
    if (Txt_Key)
    {
        Txt_Key->SetText(GetKeyLabel());
    }
}

FText UDungeonKeybindRowWidget::GetActionLabel() const
{
    if (const UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        return Settings->GetActionLabel(Action);
    }
    return FText::GetEmpty();
}

FText UDungeonKeybindRowWidget::GetKeyLabel() const
{
    if (IsWaitingForKey())
    {
        return FText::FromString(TEXT("Press a key..."));
    }

    if (const UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        return Settings->GetKeyDisplayName(Settings->GetKeyForAction(Action));
    }
    return FText::GetEmpty();
}

bool UDungeonKeybindRowWidget::IsWaitingForKey() const
{
    return OwnerPopup && OwnerPopup->IsCapturing() && OwnerPopup->GetCapturedAction() == Action;
}

bool UDungeonKeybindRowWidget::IsModified() const
{
    if (const UDungeonSettingsSubsystem* Settings = UDungeonSettingsSubsystem::Get(this))
    {
        return !Settings->IsDefaultBinding(Action);
    }
    return false;
}

void UDungeonKeybindRowWidget::HandleKeyButtonClicked()
{
    if (OwnerPopup)
    {
        OwnerPopup->BeginCapture(Action);
    }
}
