// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Settings/DungeonInputAction.h"
#include "DungeonKeybindRowWidget.generated.h"

class UButton;
class UTextBlock;
class UDungeonKeybindsWidget;

/**
 * One line of the Keybinds popup: the action name on the left and a button showing the key
 * bound to it on the right. Clicking the button asks the owning popup to capture a new key.
 *
 * BindWidget names the layout provides: Txt_Action, Btn_Key, Txt_Key.
 */
UCLASS()
class DUNGEONCORE_API UDungeonKeybindRowWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    /** Fills the row for one action; called by the popup right after the row is created. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void SetupRow(EDungeonInputAction InAction, UDungeonKeybindsWidget* InOwnerPopup);

    /** Re-reads the key from the settings subsystem (or shows "Press a key..." while capturing). */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void RefreshKey();

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    EDungeonInputAction GetAction() const { return Action; }

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FText GetActionLabel() const;

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    FText GetKeyLabel() const;

    /** True while the popup waits for a key for this row. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    bool IsWaitingForKey() const;

    /** True when this action does not use its factory key. */
    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    bool IsModified() const;

protected:
    virtual void NativeConstruct() override;

    UFUNCTION()
    void HandleKeyButtonClicked();

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_Action;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Btn_Key;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_Key;

    UPROPERTY(Transient)
    EDungeonInputAction Action = EDungeonInputAction::OpenSettings;

    UPROPERTY(Transient)
    TObjectPtr<UDungeonKeybindsWidget> OwnerPopup;
};
