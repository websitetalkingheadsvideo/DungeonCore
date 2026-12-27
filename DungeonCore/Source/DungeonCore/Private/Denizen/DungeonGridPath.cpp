// Copyright Epic Games, Inc. All Rights Reserved.

#include "Denizen/DungeonGridPath.h"

namespace DungeonGridPath
{
	TArray<int32> Flood(const TArray<int32>& Cells, const int32 GridSide, const int32 Goal)
	{
		TArray<int32> Steps;
		Steps.Init(INDEX_NONE, Cells.Num());

		if (!Cells.IsValidIndex(Goal))
		{
			return Steps;
		}

		TArray<int32> Queue;
		Queue.Add(Goal);
		Steps[Goal] = 0;

		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const int32 At = Queue[Head];
			const int32 X = At % GridSide;

			for (const int32 Move : { -1, 1, -GridSide, GridSide })
			{
				const int32 To = At + Move;
				const bool bWraps = (Move == -1 && X == 0) || (Move == 1 && X == GridSide - 1);

				if (!bWraps && Cells.IsValidIndex(To) && Cells[To] != 0 && Steps[To] == INDEX_NONE)
				{
					Steps[To] = Steps[At] + 1;
					Queue.Add(To);
				}
			}
		}

		return Steps;
	}

	int32 NextCell(const TArray<int32>& Steps, const int32 GridSide, const int32 From)
	{
		if (!Steps.IsValidIndex(From) || Steps[From] <= 0)
		{
			return INDEX_NONE;
		}

		for (const int32 Move : { -1, 1, -GridSide, GridSide })
		{
			const int32 To = From + Move;
			const bool bWraps = (Move == -1 || Move == 1) && To / GridSide != From / GridSide;

			if (!bWraps && Steps.IsValidIndex(To) && Steps[To] == Steps[From] - 1)
			{
				return To;
			}
		}

		return INDEX_NONE;
	}
}
