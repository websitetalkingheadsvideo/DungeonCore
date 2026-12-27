// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** Finding a way through the dug squares, for denizens that ignore what the player has placed. */
namespace DungeonGridPath
{
	/** Steps from every open square to Goal, -1 where it can't be reached. Cells is BP_DungeonGrid.Cells, 0 being rock. */
	TArray<int32> Flood(const TArray<int32>& Cells, int32 GridSide, int32 Goal);

	/** The square beside From that is one step nearer the goal of Steps, or -1. */
	int32 NextCell(const TArray<int32>& Steps, int32 GridSide, int32 From);
}
