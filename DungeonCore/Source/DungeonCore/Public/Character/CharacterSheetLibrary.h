#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Character/CharacterSheetStructs.h"

#include "CharacterSheetLibrary.generated.h"

class AActor;
class APlayerController;
class UDungeonCharacterSheetData;
class UDungeonCharacterSheetInspectWidget;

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

    UFUNCTION(BlueprintPure, Category = "Character")
    static FString ArchetypeIdToString(ECharacterArchetypeId ArchetypeId);

    /** Gallery exhibit labels are Family_Tier (e.g. Orcs_Worker → Orcs.Worker). */
    UFUNCTION(BlueprintPure, Category = "Character|Gallery")
    static bool TryResolveSheetIdFromGalleryActor(const AActor* Actor, FName& OutSheetId);

    UFUNCTION(BlueprintPure, Category = "Character|Gallery")
    static FText FormatInspectPanelText(const UDungeonCharacterSheetData* Sheet);

    /**
     * Toggle the gallery inspect panel for the selected exhibit.
     * Returns true when the panel is visible after the call.
     */
    UFUNCTION(BlueprintCallable, Category = "Character|Gallery", meta = (WorldContext = "WorldContextObject"))
    static bool ToggleGalleryInspectSheet(
        UObject* WorldContextObject,
        APlayerController* PlayerController,
        AActor* SelectedActor);
};
