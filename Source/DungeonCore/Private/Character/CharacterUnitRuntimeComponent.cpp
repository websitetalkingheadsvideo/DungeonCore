#include "Character/CharacterUnitRuntimeComponent.h"

#include "Character/CharacterSheetLibrary.h"
#include "Character/DungeonCharacterSheetData.h"
#include "Character/InvaderPartyStateComponent.h"

UCharacterUnitRuntimeComponent::UCharacterUnitRuntimeComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UCharacterUnitRuntimeComponent::InitializeFromSheet(
    const UDungeonCharacterSheetData* Sheet,
    const FCharacterSpawnPayload SpawnPayload)
{
    if (Sheet == nullptr)
    {
        return;
    }

    CombatSnapshot = UCharacterSheetLibrary::BuildCombatSnapshot(*Sheet, SpawnPayload);
    UCharacterSheetLibrary::InitializeUnitRuntime(CombatSnapshot, UnitRuntime);
}

void UCharacterUnitRuntimeComponent::ApplyDamage(const float Amount)
{
    if (Amount <= 0.0f)
    {
        return;
    }
    UnitRuntime.CurrentHealth = FMath::Max(0.0f, UnitRuntime.CurrentHealth - Amount);
}

float UCharacterUnitRuntimeComponent::GetEffectiveLootPull(
    const UInvaderPartyStateComponent* Party) const
{
    const float TrustLoot = Party != nullptr ? Party->GetPartyState().TrustLoot : 1.0f;
    return UCharacterSheetLibrary::GetEffectiveLootPull(CombatSnapshot.InvaderBehavior, TrustLoot);
}