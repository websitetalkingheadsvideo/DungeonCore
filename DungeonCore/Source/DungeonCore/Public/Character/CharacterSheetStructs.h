#pragma once

#include "CoreMinimal.h"
#include "Character/CharacterSheetTypes.h"
#include "CharacterSheetStructs.generated.h"

USTRUCT(BlueprintType)
struct FDungeonCharacterAbilityDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FName AbilityId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterAbilitySlot Slot = ECharacterAbilitySlot::Primary;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterDamageType DamageType = ECharacterDamageType::None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float BaseDamage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float CooldownSec = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float RangeUU = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    TArray<FName> EffectTags;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FName ParagonAbilityKey = NAME_None;
};

USTRUCT(BlueprintType)
struct FDungeonCharacterVitalsDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float MaxHealth = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float HealthRegenPerSec = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float MoveSpeed = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float BasicDamage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float AttackPeriod = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float CleavePct = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterBasicAffinity BasicAffinity = ECharacterBasicAffinity::Physical;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float BasicDefense = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float AbilityDefense = 0.0f;
};

USTRUCT(BlueprintType)
struct FDungeonCharacterRatings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    int32 BasicDamage = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    int32 AbilityDamage = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    int32 Durability = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    int32 Mobility = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    int32 Intelligence = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    int32 Wisdom = 1;
};

USTRUCT(BlueprintType)
struct FDungeonExpeditionGearDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    bool bHasRope = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float RopeLengthUU = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    bool bHasLockpick = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    bool bCanClimbWalls = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    bool bHasSustainedFlight = false;
};

USTRUCT(BlueprintType)
struct FDungeonInvaderBehaviorDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float Caution = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float CohesionBias = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float FollowerWeight = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float HelperWeight = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float ScoutRating = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float LootGreed = 0.0f;
};

USTRUCT(BlueprintType)
struct FDungeonDefenderAIDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    bool bUsesParagonAnimSet = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    float LeashRadiusUU = 900.0f;
};

/** Layer 2 — applied when spawning; not stored on the static sheet asset. */
USTRUCT(BlueprintType)
struct FCharacterSpawnPayload
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    float SpawnPowerScalar = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    float LinePowerScalar = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    ECharacterInvaderLine InvaderLine = ECharacterInvaderLine::Paragon;
};

/** Layer 2 output — effective combat numbers for this spawn instance. */
USTRUCT(BlueprintType)
struct FCharacterCombatSnapshot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FName SheetId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterArchetypeId ArchetypeId = ECharacterArchetypeId::Fighter;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonCharacterVitalsDefinition Vitals = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonCharacterRatings Ratings = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    TArray<FDungeonCharacterAbilityDefinition> Abilities;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonExpeditionGearDefinition ExpeditionGear = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonInvaderBehaviorDefinition InvaderBehavior = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    TArray<FName> StartingKnowledgeTags;
};

/** Layer 3 — per-unit simulation state. */
USTRUCT(BlueprintType)
struct FCharacterUnitRuntimeState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    float CurrentHealth = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    float NextBasicAttackTime = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    TMap<FName, float> AbilityCooldownEndTimes;
};

/** Layer 3 — party scope (invader raids); not on unit sheet. */
USTRUCT(BlueprintType)
struct FInvaderPartyRuntimeState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    FGuid PartyId;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    EInvaderPartyObjective Objective = EInvaderPartyObjective::ReachCore;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    float Cohesion = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    EInvaderPartyFormation Formation = EInvaderPartyFormation::Column;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    float TrustLoot = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character")
    TArray<FName> PartyMemoryTags;
};