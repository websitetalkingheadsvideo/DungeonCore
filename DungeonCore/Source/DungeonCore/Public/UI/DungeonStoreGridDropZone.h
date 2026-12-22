#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DungeonStoreGridDropZone.generated.h"

class UDungeonLegacyStoreHudWidget;
class UDragDropOperation;

/**
 * Full-screen hit target for store item drops (must be UUserWidget for native drag/drop in UE 5.8).
 */
UCLASS()
class DUNGEONCORE_API UDungeonStoreGridDropZone : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetOwnerHud(UDungeonLegacyStoreHudWidget* InHud);

protected:
    virtual bool NativeOnDragOver(
        const FGeometry& InGeometry,
        const FDragDropEvent& InDragDropEvent,
        UDragDropOperation* InOperation) override;

    virtual bool NativeOnDrop(
        const FGeometry& InGeometry,
        const FDragDropEvent& InDragDropEvent,
        UDragDropOperation* InOperation) override;

    virtual void NativeOnDragLeave(
        const FDragDropEvent& InDragDropEvent,
        UDragDropOperation* InOperation) override;

private:
    UPROPERTY()
    TObjectPtr<UDungeonLegacyStoreHudWidget> OwnerHud;
};