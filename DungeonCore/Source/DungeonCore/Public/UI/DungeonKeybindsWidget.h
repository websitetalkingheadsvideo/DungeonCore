// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Settings/DungeonInputAction.h"
#include "DungeonKeybindsWidget.generated.h"

class UScrollBox;
class UButton;
class UTextBlock;
class UDungeonKeybindRowWidget;
class UDungeonSettingsSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDungeonKeybindsClosed);

/**
 * Keybinds popup: lists every rebindable action with its current key and lets the player click
 * a key and press a new one. Bindings, conflict swapping and persistence live in
 * UDungeonSettingsSubsystem; this widget only captures the key and shows the rows.
 *
 * BindWidget names the WBP_Keybinds layout provides: ActionList (ScrollBox), Btn_ResetDefaults,
 * Btn_Back and optionally Txt_Status. RowWidgetClass must point at WBP_KeybindRow.
 */
UCLASS()
class DUNGEONCORE_API UDungeonKeybindsWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    /** Row widget class spawned for each bindable action (set to WBP_KeybindRow in Class Defaults). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dungeon|Settings|Keybinds")
    TSubclassOf<UDungeonKeybindRowWidget> RowWidgetClass;

    /** Fired after the popup has removed itself; the host clears and refocuses its own controls. */
    UPROPERTY(BlueprintAssignable, Category = "Dungeon|Settings|Keybinds")
    FDungeonKeybindsClosed OnCloseRequested;

    /** Rebuilds the row list from the settings subsystem. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void RefreshRows();

    /** Starts listening for the next key press and binds it to Action. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void BeginCapture(EDungeonInputAction Action);

    /** Stops listening for a key without changing any binding. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void CancelCapture();

    /** Removes the popup and tells the host it closed. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void ClosePopup();

    /** Puts every action back on its default key and saves. */
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Settings|Keybinds")
    void ResetToDefaults();

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    bool IsCapturing() const { return bCapturing; }

    UFUNCTION(BlueprintPure, Category = "Dungeon|Settings|Keybinds")
    EDungeonInputAction GetCapturedAction() const { return CapturedAction; }

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
    virtual void NativeOnFocusLost(const FFocusEvent& InFocusEvent) override;

    UFUNCTION()
    void HandleResetClicked();

    UFUNCTION()
    void HandleBackClicked();

    UFUNCTION()
    void HandleKeybindingsChanged();

    void AddSectionHeader(const FText& Title);
    void ApplyCaptureInputMode(bool bCapture);
    void UpdateStatusText();
    void PollPlayerControllerKeys();
    bool HandleCapturedKey(const FKey& PressedKey);

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UScrollBox> ActionList;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Btn_ResetDefaults;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> Btn_Back;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> Txt_Status;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UDungeonKeybindRowWidget>> Rows;

    bool bCapturing = false;
    EDungeonInputAction CapturedAction = EDungeonInputAction::OpenSettings;
};
