#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DungeonLegacyStoreHudWidget.generated.h"

class UBorder;
class UButton;
class UDungeonStoreGridDropZone;
class UDungeonStoreItemDragDropOperation;
class UDragDropOperation;

/**
 * C++ parent for WBP_DungeonHUD. Store rows use UMG drag-and-drop onto GridDropOverlay.
 */
UCLASS()
class DUNGEONCORE_API UDungeonLegacyStoreHudWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Store")
    int32 GetPressedStoreSlot() const;

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Store")
    int32 GetHoveredStoreSlot() const;

    UFUNCTION(BlueprintCallable, Category = "Dungeon|Store")
    UDungeonStoreItemDragDropOperation* CreateStoreDragOperation(const int32 StoreSlotIndex);

    bool HandleDragOverStoreItem(const UDungeonStoreItemDragDropOperation* Operation);
    bool HandleDropStoreItem(const UDungeonStoreItemDragDropOperation* Operation);
    void HandleDragLeaveStoreItem();

    void SetDungeonGridActor(AActor* InGrid);

protected:
    virtual void NativeConstruct() override;

    virtual FReply NativeOnPreviewMouseButtonDown(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent) override;

    virtual void NativeOnDragDetected(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent,
        UDragDropOperation*& OutOperation) override;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_0;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_1;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_2;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_3;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_4;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_5;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_6;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_7;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UButton> Btn_8;

    /** Transparent hit layer for drops over the play field. Add under store in Z-order. */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional, AllowPrivateAccess = true))
    TObjectPtr<UDungeonStoreGridDropZone> GridDropOverlay;

private:
    void WireStoreButtons();
    void EnsureGridDropOverlay();
    bool CallGridBoolFunction(const FName FunctionName, int32 IntArg);
    void CallGridVoidFunction(const FName FunctionName);
    void CallGridVoidFunction(const FName FunctionName, int32 IntArg);
    AActor* ResolveDungeonGrid() const;

    UPROPERTY()
    TWeakObjectPtr<AActor> DungeonGridActor;

    TArray<TObjectPtr<UButton>> StoreButtons;

    int32 PendingDragStoreSlot = -1;
};