#include "UI/DungeonLegacyStoreDragLibrary.h"

#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

FLegacyStoreDragTick UDungeonLegacyStoreDragLibrary::EvaluateLegacyStoreDrag(
    const UObject* WorldContextObject,
    const int32 HudPressedIndex,
    int32& InOutPendingPress,
    const int32 SelectedItem)
{
    FLegacyStoreDragTick Result;

    APlayerController* PlayerController =
        UGameplayStatics::GetPlayerController(WorldContextObject, 0);
    if (PlayerController == nullptr)
    {
        return Result;
    }

    const bool bLmbDown = PlayerController->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool bLmbReleased = PlayerController->WasInputKeyJustReleased(EKeys::LeftMouseButton);

    if (HudPressedIndex >= 0)
    {
        InOutPendingPress = HudPressedIndex;
    }

    if (SelectedItem >= 0)
    {
        Result.bShowGhost = true;
        Result.bTryPlaceOnLmbRelease = bLmbReleased;
        Result.PressedIndex = -1;
        Result.bAllowDigClick = false;
        return Result;
    }

    if (HudPressedIndex >= 0)
    {
        Result.PressedIndex = HudPressedIndex;
    }
    else if (bLmbDown && InOutPendingPress >= 0)
    {
        Result.PressedIndex = InOutPendingPress;
    }

    Result.bAllowDigClick = !bLmbDown && SelectedItem < 0;
    return Result;
}