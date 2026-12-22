#include "UI/DungeonStoreGridDropZone.h"

#include "UI/DungeonLegacyStoreHudWidget.h"
#include "UI/DungeonStoreItemDragDropOperation.h"

void UDungeonStoreGridDropZone::SetOwnerHud(UDungeonLegacyStoreHudWidget* InHud)
{
    OwnerHud = InHud;
}

bool UDungeonStoreGridDropZone::NativeOnDragOver(
    const FGeometry& InGeometry,
    const FDragDropEvent& InDragDropEvent,
    UDragDropOperation* InOperation)
{
    const UDungeonStoreItemDragDropOperation* StoreOp =
        Cast<UDungeonStoreItemDragDropOperation>(InOperation);
    if (StoreOp == nullptr || OwnerHud == nullptr)
    {
        return false;
    }

    return OwnerHud->HandleDragOverStoreItem(StoreOp);
}

bool UDungeonStoreGridDropZone::NativeOnDrop(
    const FGeometry& InGeometry,
    const FDragDropEvent& InDragDropEvent,
    UDragDropOperation* InOperation)
{
    const UDungeonStoreItemDragDropOperation* StoreOp =
        Cast<UDungeonStoreItemDragDropOperation>(InOperation);
    if (StoreOp == nullptr || OwnerHud == nullptr)
    {
        return false;
    }

    return OwnerHud->HandleDropStoreItem(StoreOp);
}

void UDungeonStoreGridDropZone::NativeOnDragLeave(
    const FDragDropEvent& InDragDropEvent,
    UDragDropOperation* InOperation)
{
    if (OwnerHud != nullptr)
    {
        OwnerHud->HandleDragLeaveStoreItem();
    }

    Super::NativeOnDragLeave(InDragDropEvent, InOperation);
}