#include "Character/CharacterSheetSubsystem.h"

#include "Character/CharacterSheetLibrary.h"
#include "Character/DungeonCharacterSheetData.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace CharacterSheetSeed
{
    ECharacterArchetypeId ArchetypeFromString(const FString& Value)
    {
        static const TMap<FString, ECharacterArchetypeId> Map = {
            {TEXT("Wanderer"), ECharacterArchetypeId::Wanderer},
            {TEXT("Thief"), ECharacterArchetypeId::Thief},
            {TEXT("Assassin"), ECharacterArchetypeId::Assassin},
            {TEXT("Hero"), ECharacterArchetypeId::Hero},
            {TEXT("Champion"), ECharacterArchetypeId::Champion},
            {TEXT("Tank"), ECharacterArchetypeId::Tank},
            {TEXT("Bruiser"), ECharacterArchetypeId::Bruiser},
            {TEXT("Fighter"), ECharacterArchetypeId::Fighter},
            {TEXT("Mage"), ECharacterArchetypeId::Mage},
            {TEXT("Archer"), ECharacterArchetypeId::Archer},
            {TEXT("Cleric"), ECharacterArchetypeId::Cleric},
            {TEXT("Scout"), ECharacterArchetypeId::Scout},
        };
        const ECharacterArchetypeId* Found = Map.Find(Value);
        return Found != nullptr ? *Found : ECharacterArchetypeId::Fighter;
    }

    ECharacterEntityKind EntityKindFromString(const FString& Value)
    {
        return Value.Equals(TEXT("Invader"), ESearchCase::IgnoreCase)
            ? ECharacterEntityKind::Invader
            : ECharacterEntityKind::Defender;
    }

    ECharacterInvaderLine InvaderLineFromString(const FString& Value)
    {
        return Value.Equals(TEXT("Paragon"), ESearchCase::IgnoreCase)
            ? ECharacterInvaderLine::Paragon
            : ECharacterInvaderLine::Common;
    }

    ECharacterAbilitySlot SlotFromString(const FString& Value)
    {
        if (Value.Equals(TEXT("Secondary"), ESearchCase::IgnoreCase))
        {
            return ECharacterAbilitySlot::Secondary;
        }
        if (Value.Equals(TEXT("Passive"), ESearchCase::IgnoreCase))
        {
            return ECharacterAbilitySlot::Passive;
        }
        if (Value.Equals(TEXT("Ultimate"), ESearchCase::IgnoreCase))
        {
            return ECharacterAbilitySlot::Ultimate;
        }
        return ECharacterAbilitySlot::Primary;
    }

    ECharacterDamageType DamageTypeFromString(const FString& Value)
    {
        if (Value.Equals(TEXT("Basic"), ESearchCase::IgnoreCase))
        {
            return ECharacterDamageType::Basic;
        }
        if (Value.Equals(TEXT("Ability"), ESearchCase::IgnoreCase))
        {
            return ECharacterDamageType::Ability;
        }
        return ECharacterDamageType::None;
    }

    void ParseVitals(const TSharedPtr<FJsonObject>& VitalsJson, FDungeonCharacterVitalsDefinition& OutVitals)
    {
        if (!VitalsJson.IsValid())
        {
            return;
        }
        OutVitals.MaxHealth = VitalsJson->GetNumberField(TEXT("MaxHealth"));
        OutVitals.HealthRegenPerSec = VitalsJson->GetNumberField(TEXT("HealthRegenPerSec"));
        OutVitals.MoveSpeed = VitalsJson->GetNumberField(TEXT("MoveSpeed"));
        OutVitals.BasicDamage = VitalsJson->GetNumberField(TEXT("BasicDamage"));
        OutVitals.AttackPeriod = VitalsJson->GetNumberField(TEXT("AttackPeriod"));
        OutVitals.CleavePct = VitalsJson->GetNumberField(TEXT("CleavePct"));
        OutVitals.BasicDefense = VitalsJson->GetNumberField(TEXT("BasicDefense"));
        OutVitals.AbilityDefense = VitalsJson->GetNumberField(TEXT("AbilityDefense"));
        const FString Affinity = VitalsJson->GetStringField(TEXT("BasicAffinity"));
        OutVitals.BasicAffinity = Affinity.Equals(TEXT("Energy"), ESearchCase::IgnoreCase)
            ? ECharacterBasicAffinity::Energy
            : ECharacterBasicAffinity::Physical;
    }

    void ParseRatings(const TSharedPtr<FJsonObject>& RatingsJson, FDungeonCharacterRatings& OutRatings)
    {
        if (!RatingsJson.IsValid())
        {
            return;
        }
        OutRatings.BasicDamage = static_cast<int32>(RatingsJson->GetNumberField(TEXT("BasicDamage")));
        OutRatings.AbilityDamage = static_cast<int32>(RatingsJson->GetNumberField(TEXT("AbilityDamage")));
        OutRatings.Durability = static_cast<int32>(RatingsJson->GetNumberField(TEXT("Durability")));
        OutRatings.Mobility = static_cast<int32>(RatingsJson->GetNumberField(TEXT("Mobility")));
        if (RatingsJson->HasField(TEXT("Intelligence")))
        {
            OutRatings.Intelligence = static_cast<int32>(RatingsJson->GetNumberField(TEXT("Intelligence")));
        }
        if (RatingsJson->HasField(TEXT("Wisdom")))
        {
            OutRatings.Wisdom = static_cast<int32>(RatingsJson->GetNumberField(TEXT("Wisdom")));
        }
    }

    ECharacterFamilyId FamilyFromString(const FString& Value)
    {
        static const TMap<FString, ECharacterFamilyId> Map = {
            {TEXT("Orcs"), ECharacterFamilyId::Orcs},
            {TEXT("Undead"), ECharacterFamilyId::Undead},
            {TEXT("EvilFairies"), ECharacterFamilyId::EvilFairies},
            {TEXT("Goblins"), ECharacterFamilyId::Goblins},
            {TEXT("Fungal"), ECharacterFamilyId::Fungal},
            {TEXT("Spiders"), ECharacterFamilyId::Spiders},
            {TEXT("Mutants"), ECharacterFamilyId::Mutants},
        };
        const ECharacterFamilyId* Found = Map.Find(Value);
        return Found != nullptr ? *Found : ECharacterFamilyId::Undead;
    }

    EDefenderTier TierFromString(const FString& Value)
    {
        static const TMap<FString, EDefenderTier> Map = {
            {TEXT("Worker"), EDefenderTier::Worker},
            {TEXT("Minion"), EDefenderTier::Minion},
            {TEXT("Elite"), EDefenderTier::Elite},
            {TEXT("Boss"), EDefenderTier::Boss},
            {TEXT("Hero"), EDefenderTier::Hero},
        };
        const EDefenderTier* Found = Map.Find(Value);
        return Found != nullptr ? *Found : EDefenderTier::Minion;
    }

    void ParseExpeditionGear(
        const TSharedPtr<FJsonObject>& GearJson,
        FDungeonExpeditionGearDefinition& OutGear)
    {
        if (!GearJson.IsValid())
        {
            return;
        }
        OutGear.bHasRope = GearJson->GetBoolField(TEXT("HasRope"));
        OutGear.RopeLengthUU = GearJson->GetNumberField(TEXT("RopeLengthUU"));
        OutGear.bHasLockpick = GearJson->GetBoolField(TEXT("HasLockpick"));
        OutGear.bCanClimbWalls = GearJson->GetBoolField(TEXT("CanClimbWalls"));
        OutGear.bHasSustainedFlight = GearJson->GetBoolField(TEXT("HasSustainedFlight"));
    }

    void ParseInvaderBehavior(
        const TSharedPtr<FJsonObject>& BehaviorJson,
        FDungeonInvaderBehaviorDefinition& OutBehavior)
    {
        if (!BehaviorJson.IsValid())
        {
            return;
        }
        OutBehavior.Caution = BehaviorJson->GetNumberField(TEXT("Caution"));
        OutBehavior.CohesionBias = BehaviorJson->GetNumberField(TEXT("CohesionBias"));
        OutBehavior.FollowerWeight = BehaviorJson->GetNumberField(TEXT("FollowerWeight"));
        OutBehavior.HelperWeight = BehaviorJson->GetNumberField(TEXT("HelperWeight"));
        OutBehavior.ScoutRating = BehaviorJson->GetNumberField(TEXT("ScoutRating"));
        OutBehavior.LootGreed = BehaviorJson->GetNumberField(TEXT("LootGreed"));
    }

    void ParseAbility(const TSharedPtr<FJsonObject>& AbilityJson, FDungeonCharacterAbilityDefinition& OutAbility)
    {
        if (!AbilityJson.IsValid())
        {
            return;
        }
        OutAbility.AbilityId = FName(*AbilityJson->GetStringField(TEXT("AbilityId")));
        OutAbility.Slot = SlotFromString(AbilityJson->GetStringField(TEXT("Slot")));
        OutAbility.DisplayName = FText::FromString(AbilityJson->GetStringField(TEXT("DisplayName")));
        OutAbility.DamageType = DamageTypeFromString(AbilityJson->GetStringField(TEXT("DamageType")));
        OutAbility.BaseDamage = AbilityJson->GetNumberField(TEXT("BaseDamage"));
        OutAbility.CooldownSec = AbilityJson->GetNumberField(TEXT("CooldownSec"));
        OutAbility.RangeUU = AbilityJson->GetNumberField(TEXT("RangeUU"));
        FString ParagonKey;
        if (AbilityJson->TryGetStringField(TEXT("ParagonAbilityKey"), ParagonKey))
        {
            OutAbility.ParagonAbilityKey = FName(*ParagonKey);
        }
        const TArray<TSharedPtr<FJsonValue>>* TagsArray = nullptr;
        if (AbilityJson->TryGetArrayField(TEXT("EffectTags"), TagsArray))
        {
            for (const TSharedPtr<FJsonValue>& TagValue : *TagsArray)
            {
                OutAbility.EffectTags.Add(FName(*TagValue->AsString()));
            }
        }
    }

    UDungeonCharacterSheetData* CreateSheetFromJsonObject(
        UObject* Outer,
        const TSharedPtr<FJsonObject>& SheetJson)
    {
        if (!SheetJson.IsValid() || Outer == nullptr)
        {
            return nullptr;
        }

        UDungeonCharacterSheetData* Sheet = NewObject<UDungeonCharacterSheetData>(Outer);
        Sheet->SheetId = FName(*SheetJson->GetStringField(TEXT("SheetId")));
        Sheet->EntityKind = EntityKindFromString(SheetJson->GetStringField(TEXT("EntityKind")));
        Sheet->ArchetypeId = ArchetypeFromString(SheetJson->GetStringField(TEXT("ArchetypeId")));
        Sheet->DisplayName = FText::FromString(SheetJson->GetStringField(TEXT("DisplayName")));

        FString Tagline;
        if (SheetJson->TryGetStringField(TEXT("Tagline"), Tagline))
        {
            Sheet->Tagline = FText::FromString(Tagline);
        }

        FString ShortDescription;
        if (SheetJson->TryGetStringField(TEXT("ShortDescription"), ShortDescription))
        {
            Sheet->ShortDescription = FText::FromString(ShortDescription);
        }

        FString ParagonRef;
        if (SheetJson->TryGetStringField(TEXT("ParagonRef"), ParagonRef))
        {
            Sheet->ParagonRef = FName(*ParagonRef);
        }

        if (Sheet->EntityKind == ECharacterEntityKind::Invader)
        {
            Sheet->DefaultInvaderLine = InvaderLineFromString(SheetJson->GetStringField(TEXT("InvaderLine")));
        }
        else
        {
            FString FamilyId;
            if (SheetJson->TryGetStringField(TEXT("FamilyId"), FamilyId))
            {
                Sheet->DefenderFamilyId = FamilyFromString(FamilyId);
            }
            FString Tier;
            if (SheetJson->TryGetStringField(TEXT("Tier"), Tier))
            {
                Sheet->DefenderTier = TierFromString(Tier);
            }
        }

        const TSharedPtr<FJsonObject>* VitalsObject = nullptr;
        if (SheetJson->TryGetObjectField(TEXT("Vitals"), VitalsObject))
        {
            ParseVitals(*VitalsObject, Sheet->Vitals);
        }

        const TSharedPtr<FJsonObject>* RatingsObject = nullptr;
        if (SheetJson->TryGetObjectField(TEXT("Ratings"), RatingsObject))
        {
            ParseRatings(*RatingsObject, Sheet->Ratings);
        }

        const TSharedPtr<FJsonObject>* GearObject = nullptr;
        if (SheetJson->TryGetObjectField(TEXT("ExpeditionGear"), GearObject))
        {
            ParseExpeditionGear(*GearObject, Sheet->ExpeditionGear);
        }

        const TSharedPtr<FJsonObject>* BehaviorObject = nullptr;
        if (SheetJson->TryGetObjectField(TEXT("InvaderBehavior"), BehaviorObject))
        {
            ParseInvaderBehavior(*BehaviorObject, Sheet->InvaderBehavior);
        }

        const TArray<TSharedPtr<FJsonValue>>* AbilitiesArray = nullptr;
        if (SheetJson->TryGetArrayField(TEXT("Abilities"), AbilitiesArray))
        {
            for (const TSharedPtr<FJsonValue>& AbilityValue : *AbilitiesArray)
            {
                FDungeonCharacterAbilityDefinition Ability;
                ParseAbility(AbilityValue->AsObject(), Ability);
                Sheet->Abilities.Add(Ability);
            }
        }

        const TArray<TSharedPtr<FJsonValue>>* KnowledgeArray = nullptr;
        if (SheetJson->TryGetArrayField(TEXT("StartingKnowledgeTags"), KnowledgeArray))
        {
            for (const TSharedPtr<FJsonValue>& TagValue : *KnowledgeArray)
            {
                Sheet->StartingKnowledgeTags.Add(FName(*TagValue->AsString()));
            }
        }

        return Sheet;
    }
}

void UCharacterSheetSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    const FString DefaultJsonPath = FPaths::Combine(
        FPaths::ProjectDir(),
        TEXT("../Data/character-sheets.json"));

    if (!TryLoadSheetsFromJson(DefaultJsonPath))
    {
        SeedDefaultSheets();
    }
}

const UDungeonCharacterSheetData* UCharacterSheetSubsystem::GetSheetById(const FName SheetId) const
{
    const TObjectPtr<UDungeonCharacterSheetData>* Found = SheetsById.Find(SheetId);
    return Found != nullptr ? Found->Get() : nullptr;
}

FCharacterCombatSnapshot UCharacterSheetSubsystem::BuildSnapshotForSheet(
    const FName SheetId,
    const FCharacterSpawnPayload SpawnPayload) const
{
    const UDungeonCharacterSheetData* Sheet = GetSheetById(SheetId);
    return UCharacterSheetLibrary::BuildCombatSnapshotFromAsset(Sheet, SpawnPayload);
}

void UCharacterSheetSubsystem::RegisterSheet(UDungeonCharacterSheetData* Sheet)
{
    if (Sheet == nullptr || Sheet->SheetId.IsNone())
    {
        return;
    }
    SheetsById.Add(Sheet->SheetId, Sheet);
}

bool UCharacterSheetSubsystem::TryLoadSheetsFromJson(const FString& AbsoluteFilePath)
{
    FString JsonText;
    if (!FPaths::FileExists(AbsoluteFilePath) || !FFileHelper::LoadFileToString(JsonText, *AbsoluteFilePath))
    {
        return false;
    }

    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* SheetsArray = nullptr;
    if (!Root->TryGetArrayField(TEXT("sheets"), SheetsArray))
    {
        return false;
    }

    SheetsById.Reset();
    for (const TSharedPtr<FJsonValue>& SheetValue : *SheetsArray)
    {
        UDungeonCharacterSheetData* Sheet = CharacterSheetSeed::CreateSheetFromJsonObject(
            GetTransientPackage(),
            SheetValue->AsObject());
        if (Sheet != nullptr)
        {
            RegisterSheet(Sheet);
        }
    }

    return SheetsById.Num() > 0;
}

void UCharacterSheetSubsystem::SeedDefaultSheets()
{
    SheetsById.Reset();

    auto RegisterMinimal = [this](const FName Id, ECharacterEntityKind Kind, ECharacterArchetypeId Archetype)
    {
        UDungeonCharacterSheetData* Sheet = NewObject<UDungeonCharacterSheetData>(GetTransientPackage());
        Sheet->SheetId = Id;
        Sheet->EntityKind = Kind;
        Sheet->ArchetypeId = Archetype;
        Sheet->DisplayName = FText::FromName(Id);
        Sheet->Vitals.MaxHealth = 50.0f;
        Sheet->Vitals.MoveSpeed = 280.0f;
        Sheet->Vitals.BasicDamage = 8.0f;
        Sheet->Vitals.AttackPeriod = 1.0f;
        RegisterSheet(Sheet);
    };

    RegisterMinimal(TEXT("Invader.Tank.Greystone"), ECharacterEntityKind::Invader, ECharacterArchetypeId::Tank);
    RegisterMinimal(TEXT("Invader.Thief.Common"), ECharacterEntityKind::Invader, ECharacterArchetypeId::Thief);
    RegisterMinimal(TEXT("Orcs.Elite"), ECharacterEntityKind::Defender, ECharacterArchetypeId::Bruiser);
    RegisterMinimal(TEXT("Undead.Hero.Sevarog"), ECharacterEntityKind::Defender, ECharacterArchetypeId::Tank);
}