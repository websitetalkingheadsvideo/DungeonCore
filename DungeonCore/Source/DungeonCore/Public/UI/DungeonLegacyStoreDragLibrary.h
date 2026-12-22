#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DungeonLegacyStoreDragLibrary.generated.h"

class APlayerController;

USTRUCT(BlueprintType)
struct FLegacyStoreDragTick
{
    GENERATED_BODY()

    /** Pass to legacy UpdateDrag arm branch (Pressed pin). -1 when not arming this frame. */
    UPROPERTY(BlueprintReadOnly, Category = "Store")
    int32 PressedIndex = -1;

    /** True when SelectedItem >= 0 — move ghost, do not treat Pressed < 0 as drop. */
    UPROPERTY(BlueprintReadOnly, Category = "Store")
    bool bShowGhost = false;

    /** True on LMB release while an item is selected — call TryPlace then clear selection. */
    UPROPERTY(BlueprintReadOnly, Category = "Store")
    bool bTryPlaceOnLmbRelease = false;

    /** True when idle on grid (no store drag) — safe to run OnLeftClick / dig. */
    UPROPERTY(BlueprintReadOnly, Category = "Store")
    bool bAllowDigClick = false;
};

/**
 * Hold → move → release store placement. Use from BP_DungeonGrid TickStore / UpdateDrag.
 */
UCLASS()
class DUNGEONCORE_API UDungeonLegacyStoreDragLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Dungeon|Store", meta = (WorldContext = "WorldContextObject"))
    static FLegacyStoreDragTick EvaluateLegacyStoreDrag(
        const UObject* WorldContextObject,
        const int32 HudPressedIndex,
        UPARAM(ref) int32& InOutPendingPress,
        const int32 SelectedItem);
};