#pragma once

#include "CoreMinimal.h"
#include "Components/Border.h"
#include "DungeonStoreGridDropZone.generated.h"

class UDungeonLegacyStoreHudWidget;
class UDragDropOperation;

/**
 * Full-screen (or play-area) hit target for store item drops.
 */
UCLASS()
class DUNGEONCORE_API UDungeonStoreGridDropZone : public UBorder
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