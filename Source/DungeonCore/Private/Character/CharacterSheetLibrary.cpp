#include "Character/CharacterSheetLibrary.h"

#include "Character/DungeonCharacterSheetData.h"

namespace CharacterSheetLibrary
{
    float ScaleFloat(const float Value, const float Multiplier)
    {
        return Value * Multiplier;
    }
}

float UCharacterSheetLibrary::ComputePowerMultiplier(const FCharacterSpawnPayload& SpawnPayload)
{
    return FMath::Max(0.01f, SpawnPayload.SpawnPowerScalar * SpawnPayload.LinePowerScalar);
}

FCharacterCombatSnapshot UCharacterSheetLibrary::BuildCombatSnapshot(
    const UDungeonCharacterSheetData& Sheet,
    const FCharacterSpawnPayload& SpawnPayload)
{
    const float PowerMultiplier = ComputePowerMultiplier(SpawnPayload);

    FCharacterCombatSnapshot Snapshot;
    Snapshot.SheetId = Sheet.SheetId;
    Snapshot.ArchetypeId = Sheet.ArchetypeId;
    Snapshot.Ratings = Sheet.Ratings;
    Snapshot.Abilities = Sheet.Abilities;
    Snapshot.ExpeditionGear = Sheet.ExpeditionGear;
    Snapshot.InvaderBehavior = Sheet.InvaderBehavior;
    Snapshot.StartingKnowledgeTags = Sheet.StartingKnowledgeTags;

    Snapshot.Vitals = Sheet.Vitals;
    Snapshot.Vitals.MaxHealth = CharacterSheetLibrary::ScaleFloat(Sheet.Vitals.MaxHealth, PowerMultiplier);
    Snapshot.Vitals.HealthRegenPerSec = CharacterSheetLibrary::ScaleFloat(Sheet.Vitals.HealthRegenPerSec, PowerMultiplier);
    Snapshot.Vitals.BasicDamage = CharacterSheetLibrary::ScaleFloat(Sheet.Vitals.BasicDamage, PowerMultiplier);

    for (FDungeonCharacterAbilityDefinition& Ability : Snapshot.Abilities)
    {
        if (Ability.DamageType != ECharacterDamageType::None)
        {
            Ability.BaseDamage = CharacterSheetLibrary::ScaleFloat(Ability.BaseDamage, PowerMultiplier);
        }
    }

    return Snapshot;
}

FCharacterCombatSnapshot UCharacterSheetLibrary::BuildCombatSnapshotFromAsset(
    const UDungeonCharacterSheetData* Sheet,
    FCharacterSpawnPayload SpawnPayload)
{
    if (Sheet == nullptr)
    {
        return FCharacterCombatSnapshot();
    }
    return BuildCombatSnapshot(*Sheet, SpawnPayload);
}

void UCharacterSheetLibrary::InitializeUnitRuntime(
    const FCharacterCombatSnapshot& Snapshot,
    FCharacterUnitRuntimeState& OutRuntime)
{
    OutRuntime.CurrentHealth = Snapshot.Vitals.MaxHealth;
    OutRuntime.NextBasicAttackTime = 0.0f;
    OutRuntime.AbilityCooldownEndTimes.Reset();
    for (const FDungeonCharacterAbilityDefinition& Ability : Snapshot.Abilities)
    {
        OutRuntime.AbilityCooldownEndTimes.Add(Ability.AbilityId, 0.0f);
    }
}

float UCharacterSheetLibrary::GetEffectiveLootPull(
    const FDungeonInvaderBehaviorDefinition& Behavior,
    const float PartyTrustLoot)
{
    return FMath::Clamp(Behavior.LootGreed * PartyTrustLoot, 0.0f, 1.0f);
}