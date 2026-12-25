// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DungeonSneakerTypes.generated.h"

/** What a sneaking denizen is doing. */
UENUM(BlueprintType)
enum class EDungeonSneakerState : uint8
{
	/** At home, not looking for anyone. */
	Resting,

	/** Loose in the dungeon and unseen. */
	Hunting,

	/** Mid-attack, in plain sight. */
	Striking,

	/** Running home after an attack or after being noticed. */
	Fleeing
};

/** What the dungeon must react to after a call to ADungeonSneaker::Advance. */
UENUM(BlueprintType)
enum class EDungeonSneakerEvent : uint8
{
	None,

	/** One of the player's monsters noticed him. */
	Spotted,

	/** He killed the monster at OutVictim, which the caller must now remove. */
	Killed
};

/** The saved part of a sneaking denizen. */
USTRUCT(BlueprintType)
struct FDungeonSneakerSave
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	bool bActive = false;

	UPROPERTY(BlueprintReadWrite)
	int32 HomeCell = INDEX_NONE;

	UPROPERTY(BlueprintReadWrite)
	int32 Cell = INDEX_NONE;

	UPROPERTY(BlueprintReadWrite)
	float RestLeft = 0.0f;
};
