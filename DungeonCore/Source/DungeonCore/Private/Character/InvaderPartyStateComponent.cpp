#include "Character/InvaderPartyStateComponent.h"

UInvaderPartyStateComponent::UInvaderPartyStateComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UInvaderPartyStateComponent::InitializeParty(const FGuid& InPartyId)
{
    PartyState.PartyId = InPartyId;
    PartyState.Objective = EInvaderPartyObjective::ReachCore;
    PartyState.Cohesion = 0.5f;
    PartyState.Formation = EInvaderPartyFormation::Column;
    PartyState.TrustLoot = 1.0f;
    PartyState.PartyMemoryTags.Reset();
}

void UInvaderPartyStateComponent::AddPartyMemoryTag(const FName Tag)
{
    PartyState.PartyMemoryTags.AddUnique(Tag);
}

bool UInvaderPartyStateComponent::PartyKnowsTag(const FName Tag) const
{
    return PartyState.PartyMemoryTags.Contains(Tag);
}

TArray<FName> UInvaderPartyStateComponent::GetEffectiveKnowledgeTags(
    const TArray<FName>& UnitStartingTags) const
{
    TArray<FName> Combined = UnitStartingTags;
    for (const FName Tag : PartyState.PartyMemoryTags)
    {
        Combined.AddUnique(Tag);
    }
    return Combined;
}

void UInvaderPartyStateComponent::SetTrustLoot(const float TrustLoot)
{
    PartyState.TrustLoot = FMath::Clamp(TrustLoot, 0.0f, 1.0f);
}

void UInvaderPartyStateComponent::SetCohesion(const float Cohesion)
{
    PartyState.Cohesion = FMath::Clamp(Cohesion, 0.0f, 1.0f);
}