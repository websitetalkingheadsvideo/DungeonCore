// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DungeonInputAction.generated.h"

/**
 * Every keyboard action the dungeon lets the player rebind in the Keybinds popup.
 *
 * Order here is the order the popup lists them in. The default key, label and section of each
 * action live beside the table in DungeonSettingsSubsystem.cpp.
 */
UENUM(BlueprintType)
enum class EDungeonInputAction : uint8
{
    OpenSettings      UMETA(DisplayName = "Open / Close Settings"),
    ToggleInventory   UMETA(DisplayName = "Inventory"),
    FollowMonster     UMETA(DisplayName = "Follow Selected Monster"),
    NextMonster       UMETA(DisplayName = "Select Next Monster"),
    HideOthers        UMETA(DisplayName = "Hide / Show Other Monsters"),
    CenterCamera      UMETA(DisplayName = "Center Camera"),
    ToggleCinematic   UMETA(DisplayName = "Cinematic / Roam View"),
    RotateLeft        UMETA(DisplayName = "Rotate Item / Core Left"),
    RotateRight       UMETA(DisplayName = "Rotate Item / Core Right"),
    PanForward        UMETA(DisplayName = "Pan Camera Forward"),
    PanBack           UMETA(DisplayName = "Pan Camera Back"),
    PanLeft           UMETA(DisplayName = "Pan Camera Left"),
    PanRight          UMETA(DisplayName = "Pan Camera Right"),
    TurnLeft          UMETA(DisplayName = "Rotate Camera Left"),
    TurnRight         UMETA(DisplayName = "Rotate Camera Right")
};
