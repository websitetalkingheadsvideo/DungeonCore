#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Character/CharacterSheetStructs.h"

#include "CharacterUnitRuntimeComponent.generated.h"

class UDungeonCharacterSheetData;
class UInvaderPartyStateComponent;

UCLASS(ClassGroup = (Dungeon), meta = (BlueprintSpawnableComponent))
class DUNGEONCORE_API UCharacterUnitRuntimeComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCharacterUnitRuntimeComponent();

    UFUNCTION(BlueprintCallable, Category = "Character")
    void InitializeFromSheet(
        const UDungeonCharacterSheetData* Sheet,
        FCharacterSpawnPayload SpawnPayload);

    UFUNCTION(BlueprintPure, Category = "Character")
    const FCharacterCombatSnapshot& GetCombatSnapshot() const { return CombatSnapshot; }

    UFUNCTION(BlueprintPure, Category = "Character")
    const FCharacterUnitRuntimeState& GetUnitRuntime() const { return UnitRuntime; }

    UFUNCTION(BlueprintCallable, Category = "Character")
    void ApplyDamage(float Amount);

    UFUNCTION(BlueprintPure, Category = "Character")
    bool IsAlive() const { return UnitRuntime.CurrentHealth > 0.0f; }

    UFUNCTION(BlueprintPure, Category = "Character")
    float GetEffectiveLootPull(const UInvaderPartyStateComponent* Party) const;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character")
    FCharacterCombatSnapshot CombatSnapshot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character")
    FCharacterUnitRuntimeState UnitRuntime;
};