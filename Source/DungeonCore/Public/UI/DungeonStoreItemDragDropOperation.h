#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "DungeonStoreItemDragDropOperation.generated.h"

class UDungeonLegacyStoreHudWidget;

/**
 * Payload when dragging a store row onto the dungeon grid.
 */
UCLASS()
class DUNGEONCORE_API UDungeonStoreItemDragDropOperation : public UDragDropOperation
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Store")
    int32 StoreSlotIndex = -1;

    UPROPERTY(BlueprintReadOnly, Category = "Dungeon|Store")
    TObjectPtr<UDungeonLegacyStoreHudWidget> SourceHud = nullptr;
};