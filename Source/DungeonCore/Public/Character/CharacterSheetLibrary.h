#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Character/CharacterSheetStructs.h"

#include "CharacterSheetLibrary.generated.h"

class UDungeonCharacterSheetData;

UCLASS()
class DUNGEONCORE_API UCharacterSheetLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    static FCharacterCombatSnapshot BuildCombatSnapshot(
        const UDungeonCharacterSheetData& Sheet,
        const FCharacterSpawnPayload& SpawnPayload);

    UFUNCTION(BlueprintCallable, Category = "Character")
    static FCharacterCombatSnapshot BuildCombatSnapshotFromAsset(
        const UDungeonCharacterSheetData* Sheet,
        FCharacterSpawnPayload SpawnPayload);

    static void InitializeUnitRuntime(
        const FCharacterCombatSnapshot& Snapshot,
        FCharacterUnitRuntimeState& OutRuntime);

    UFUNCTION(BlueprintPure, Category = "Character")
    static float GetEffectiveLootPull(
        const FDungeonInvaderBehaviorDefinition& Behavior,
        float PartyTrustLoot);

    UFUNCTION(BlueprintPure, Category = "Character")
    static float ComputePowerMultiplier(const FCharacterSpawnPayload& SpawnPayload);
};