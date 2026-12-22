// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "DungeonRunDifficulty.generated.h"

/**
 * Run-wide difficulty tier.
 *
 * One value per run, chosen on the New Game card, persisted in FDungeonSnapshot and read by every
 * system that scales an outcome through UDungeonDifficultySubsystem. The enumerator order matches
 * the order of the buttons on the card (0 = Sanctuary, 1 = Standard, 2 = Iron Ley).
 */
UENUM(BlueprintType)
enum class EDungeonRunDifficulty : uint8
{
	/** Forgiving: interrupted work is kept, streaks preserved where an outcome row allows. */
	Sanctuary UMETA(DisplayName = "Sanctuary Accord"),

	/** Default tier. */
	Standard UMETA(DisplayName = "Standard Delve"),

	/** Punishing: interrupted work is lost. */
	IronLey UMETA(DisplayName = "Iron Ley Compact")
};

/** What the three per-tier numbers on an outcome row mean. */
UENUM(BlueprintType)
enum class EDifficultyOutcomeKind : uint8
{
	/** 0..1 fraction, e.g. the share of a worker job that is banked. */
	Ratio UMETA(DisplayName = "Ratio"),

	/** Seconds of strategic or combat time. */
	Seconds UMETA(DisplayName = "Seconds"),

	/** Scaling factor applied to a base cost or rate. */
	Multiplier UMETA(DisplayName = "Multiplier"),

	/** Whole count, e.g. extra invaders. */
	Count UMETA(DisplayName = "Count")
};

/**
 * One row of DT_DifficultyOutcomes: a named outcome with one value per tier.
 *
 * Adding a difficulty-scaled behaviour is a new row here plus a
 * UDungeonDifficultySubsystem::GetOutcomeValue call at the site that cares - no widget change and
 * no new enum branch. Rows with bImplemented = false are documented but not yet live.
 */
USTRUCT(BlueprintType)
struct FDifficultyOutcomeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Key gameplay asks for. Stored in the row too, so a dump can list what the table provides. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	FName OutcomeKey;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	EDifficultyOutcomeKind Kind = EDifficultyOutcomeKind::Ratio;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	double Sanctuary = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	double Standard = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	double IronLey = 0.0;

	/** False until design assigns numbers; readers treat a false row as "not live yet". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	bool bImplemented = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Difficulty")
	FString Notes;

	/** The column for Tier. */
	double GetValueForTier(const EDungeonRunDifficulty Tier) const
	{
		switch (Tier)
		{
		case EDungeonRunDifficulty::Sanctuary:
			return Sanctuary;
		case EDungeonRunDifficulty::IronLey:
			return IronLey;
		case EDungeonRunDifficulty::Standard:
		default:
			return Standard;
		}
	}
};
