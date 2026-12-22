#pragma once

#include "CoreMinimal.h"
#include "CharacterSheetTypes.generated.h"

UENUM(BlueprintType)
enum class ECharacterEntityKind : uint8
{
    Defender,
    Invader
};

UENUM(BlueprintType)
enum class ECharacterArchetypeId : uint8
{
    Wanderer,
    Thief,
    Assassin,
    Hero,
    Champion,
    Tank,
    Bruiser,
    Fighter,
    Mage,
    Archer,
    Cleric,
    Scout
};

UENUM(BlueprintType)
enum class ECharacterReferenceTier : uint8
{
    Fodder,
    Standard,
    Veteran
};

UENUM(BlueprintType)
enum class ECharacterStatSource : uint8
{
    ParagonWiki,
    TierBaseline,
    HandTuned
};

UENUM(BlueprintType)
enum class ECharacterInvaderLine : uint8
{
    Common,
    Paragon
};

UENUM(BlueprintType)
enum class EDefenderTier : uint8
{
    Worker,
    Minion,
    Elite,
    Boss,
    Hero
};

UENUM(BlueprintType)
enum class ECharacterFamilyId : uint8
{
    Orcs,
    Undead,
    EvilFairies,
    Goblins,
    Fungal,
    Spiders,
    Mutants
};

UENUM(BlueprintType)
enum class ECharacterAbilitySlot : uint8
{
    Passive,
    Primary,
    Secondary,
    Ultimate
};

UENUM(BlueprintType)
enum class ECharacterDamageType : uint8
{
    None,
    Basic,
    Ability
};

UENUM(BlueprintType)
enum class ECharacterBasicAffinity : uint8
{
    Physical,
    Energy
};

UENUM(BlueprintType)
enum class EInvaderPartyObjective : uint8
{
    ReachCore,
    BaitRoom,
    DecoyCore,
    Flee
};

UENUM(BlueprintType)
enum class EInvaderPartyFormation : uint8
{
    Column,
    Scatter,
    Hold
};