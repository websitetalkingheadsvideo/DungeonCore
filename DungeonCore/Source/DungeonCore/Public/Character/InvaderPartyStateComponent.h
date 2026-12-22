#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Character/CharacterSheetStructs.h"

#include "InvaderPartyStateComponent.generated.h"

UCLASS(ClassGroup = (Dungeon), meta = (BlueprintSpawnableComponent))
class DUNGEONCORE_API UInvaderPartyStateComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInvaderPartyStateComponent();

    UFUNCTION(BlueprintCallable, Category = "Character")
    void InitializeParty(const FGuid& InPartyId);

    UFUNCTION(BlueprintPure, Category = "Character")
    const FInvaderPartyRuntimeState& GetPartyState() const { return PartyState; }

    UFUNCTION(BlueprintCallable, Category = "Character")
    void AddPartyMemoryTag(FName Tag);

    UFUNCTION(BlueprintPure, Category = "Character")
    bool PartyKnowsTag(FName Tag) const;

    UFUNCTION(BlueprintPure, Category = "Character")
    TArray<FName> GetEffectiveKnowledgeTags(const TArray<FName>& UnitStartingTags) const;

    UFUNCTION(BlueprintCallable, Category = "Character")
    void SetTrustLoot(float TrustLoot);

    UFUNCTION(BlueprintCallable, Category = "Character")
    void SetCohesion(float Cohesion);

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FInvaderPartyRuntimeState PartyState;
};