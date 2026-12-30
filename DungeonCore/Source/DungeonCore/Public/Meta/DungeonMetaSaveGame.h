#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Meta/DungeonMetaTypes.h"
#include "DungeonMetaSaveGame.generated.h"

UCLASS()
class DUNGEONCORE_API UDungeonMetaSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 CoreLevel = 1;

	UPROPERTY()
	float CoreXP = 0.0f;

	UPROPERTY()
	float CoreHealth = 120.0f;

	UPROPERTY()
	float Reputation = 50.0f;

	UPROPERTY()
	float WorkerXP = 0.0f;

	UPROPERTY()
	int32 WorkerLevel = 1;

	UPROPERTY()
	int32 TutorialStep = 0;

	UPROPERTY()
	bool bTutorialDone = false;

	UPROPERTY()
	int32 CurrentStratum = 0;

	UPROPERTY()
	int32 RaidNumber = 0;

	UPROPERTY()
	bool bFirstRaidDone = false;

	UPROPERTY()
	int32 ExtraBuildIndex = 0;

	UPROPERTY()
	TArray<int32> PoweredRooms;

	UPROPERTY()
	TArray<int32> MetaItemIds;

	UPROPERTY()
	TArray<int32> MetaItemCells;

	UPROPERTY()
	TArray<float> MetaItemHealth;

	UPROPERTY()
	TArray<bool> MetaItemActive;
};
