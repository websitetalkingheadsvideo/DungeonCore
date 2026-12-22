// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DungeonRunSettings.generated.h"

/**
 * Run-wide map size, chosen on the New Game card.
 *
 * Independent of EDungeonRunDifficulty and of the run's single Randomness value: changing the
 * map size must never change how often events fire or which heroes spawn. The enumerator order
 * matches the order of the buttons on the card (0 = Small, 1 = Medium, 2 = Large).
 */
UENUM(BlueprintType)
enum class EDungeonMapSize : uint8
{
	/** 25 x 25 dig envelope. */
	Small UMETA(DisplayName = "Small"),

	/** 35 x 35 dig envelope. Default. */
	Medium UMETA(DisplayName = "Medium"),

	/** 49 x 49 dig envelope. */
	Large UMETA(DisplayName = "Large")
};

/**
 * Helpers for the run-settings enum.
 *
 * A UENUM cannot carry member functions, so the per-enumerator data lives here. These are
 * constexpr so the grid's Array_Resize can use them without a runtime call.
 */
namespace DungeonRunSettings
{
	/** Number of buttons on each run-settings row of the New Game card. */
	constexpr int32 MapSizeCount = 3;

	/** Side of the dig envelope in blocks. Odd, so a 3x3 core stays centred. */
	constexpr int32 GetBoundsSide(const EDungeonMapSize Size)
	{
		switch (Size)
		{
		case EDungeonMapSize::Small:
			return 25;
		case EDungeonMapSize::Large:
			return 49;
		case EDungeonMapSize::Medium:
		default:
			return 35;
		}
	}

	/**
	 * Seconds between scheduler checks. Fixed: the run's single Randomness value drives the
	 * chance that a check actually fires, not how often the check happens.
	 */
	constexpr float EventCheckIntervalSeconds = 120.0f;

	/**
	 * Probability that a check fires an event, taken from the run's single Randomness value
	 * (0 Low, 1 Medium, 2 High). At a 120 second check that is roughly one event every
	 * 20 / 10 / 5 minutes, before any dungeon-tier rate modifier.
	 */
	constexpr float GetEventRollChance(const int32 Randomness)
	{
		switch (Randomness)
		{
		case 0: // Low
			return 0.1f;
		case 2: // High
			return 0.4f;
		case 1: // Medium
		default:
			return 0.2f;
		}
	}
}
