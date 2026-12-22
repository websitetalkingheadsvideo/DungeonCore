#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Character/CharacterSheetStructs.h"
#include "Character/CharacterSheetTypes.h"

#include "DungeonCharacterSheetData.generated.h"

/** Layer 1 — designer / JSON-backed definition (read-only at runtime). */
UCLASS(BlueprintType)
class DUNGEONCORE_API UDungeonCharacterSheetData : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FName SheetId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterEntityKind EntityKind = ECharacterEntityKind::Defender;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterArchetypeId ArchetypeId = ECharacterArchetypeId::Fighter;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FText Tagline;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FText ShortDescription;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FName ParagonRef = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterReferenceTier ReferenceTier = ECharacterReferenceTier::Standard;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterStatSource StatSource = ECharacterStatSource::HandTuned;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    ECharacterInvaderLine DefaultInvaderLine = ECharacterInvaderLine::Common;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character", meta = (EditCondition = "EntityKind == ECharacterEntityKind::Defender"))
    ECharacterFamilyId DefenderFamilyId = ECharacterFamilyId::Undead;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character", meta = (EditCondition = "EntityKind == ECharacterEntityKind::Defender"))
    EDefenderTier DefenderTier = EDefenderTier::Minion;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonCharacterVitalsDefinition Vitals = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonCharacterRatings Ratings = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    TArray<FDungeonCharacterAbilityDefinition> Abilities;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonExpeditionGearDefinition ExpeditionGear = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character", meta = (EditCondition = "EntityKind == ECharacterEntityKind::Invader"))
    FDungeonInvaderBehaviorDefinition InvaderBehavior = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    FDungeonDefenderAIDefinition DefenderAI = {};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Character")
    TArray<FName> StartingKnowledgeTags;

    virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};
