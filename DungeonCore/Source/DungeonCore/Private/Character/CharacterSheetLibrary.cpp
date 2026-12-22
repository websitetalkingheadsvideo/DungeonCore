#include "Character/CharacterSheetLibrary.h"

#include "Character/CharacterSheetSubsystem.h"
#include "Character/DungeonCharacterSheetData.h"
#include "UI/DungeonCharacterSheetInspectWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace CharacterSheetLibraryPrivate
{
    float ScaleFloat(const float Value, const float Multiplier)
    {
        return Value * Multiplier;
    }

    const TCHAR* AbilitySlotLabel(const ECharacterAbilitySlot Slot)
    {
        switch (Slot)
        {
        case ECharacterAbilitySlot::Passive:
            return TEXT("Passive");
        case ECharacterAbilitySlot::Secondary:
            return TEXT("Secondary");
        case ECharacterAbilitySlot::Ultimate:
            return TEXT("Ultimate");
        case ECharacterAbilitySlot::Primary:
        default:
            return TEXT("Primary");
        }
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
    Snapshot.Vitals.MaxHealth = CharacterSheetLibraryPrivate::ScaleFloat(Sheet.Vitals.MaxHealth, PowerMultiplier);
    Snapshot.Vitals.HealthRegenPerSec = CharacterSheetLibraryPrivate::ScaleFloat(Sheet.Vitals.HealthRegenPerSec, PowerMultiplier);
    Snapshot.Vitals.BasicDamage = CharacterSheetLibraryPrivate::ScaleFloat(Sheet.Vitals.BasicDamage, PowerMultiplier);

    for (FDungeonCharacterAbilityDefinition& Ability : Snapshot.Abilities)
    {
        if (Ability.DamageType != ECharacterDamageType::None)
        {
            Ability.BaseDamage = CharacterSheetLibraryPrivate::ScaleFloat(Ability.BaseDamage, PowerMultiplier);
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

FString UCharacterSheetLibrary::ArchetypeIdToString(const ECharacterArchetypeId ArchetypeId)
{
    switch (ArchetypeId)
    {
    case ECharacterArchetypeId::Wanderer:
        return TEXT("Wanderer");
    case ECharacterArchetypeId::Thief:
        return TEXT("Thief");
    case ECharacterArchetypeId::Assassin:
        return TEXT("Assassin");
    case ECharacterArchetypeId::Hero:
        return TEXT("Hero");
    case ECharacterArchetypeId::Champion:
        return TEXT("Champion");
    case ECharacterArchetypeId::Tank:
        return TEXT("Tank");
    case ECharacterArchetypeId::Bruiser:
        return TEXT("Bruiser");
    case ECharacterArchetypeId::Mage:
        return TEXT("Mage");
    case ECharacterArchetypeId::Archer:
        return TEXT("Archer");
    case ECharacterArchetypeId::Cleric:
        return TEXT("Cleric");
    case ECharacterArchetypeId::Scout:
        return TEXT("Scout");
    case ECharacterArchetypeId::Fighter:
    default:
        return TEXT("Fighter");
    }
}

bool UCharacterSheetLibrary::TryResolveSheetIdFromGalleryActor(const AActor* Actor, FName& OutSheetId)
{
    OutSheetId = NAME_None;
    if (Actor == nullptr)
    {
        return false;
    }

    for (const FName& Tag : Actor->Tags)
    {
        const FString TagString = Tag.ToString();
        if (TagString.StartsWith(TEXT("SheetId_")))
        {
            OutSheetId = FName(*TagString.RightChop(8));
            return !OutSheetId.IsNone();
        }
    }

    const FString Label = Actor->GetActorNameOrLabel();
    static const TArray<FString> TierSuffixes = {
        TEXT("Worker"),
        TEXT("Minion"),
        TEXT("Elite"),
        TEXT("Boss"),
        TEXT("Hero"),
    };

    for (const FString& Tier : TierSuffixes)
    {
        const FString Suffix = FString::Printf(TEXT("_%s"), *Tier);
        if (Label.EndsWith(Suffix))
        {
            const FString Family = Label.LeftChop(Suffix.Len());
            if (!Family.IsEmpty())
            {
                OutSheetId = FName(*FString::Printf(TEXT("%s.%s"), *Family, *Tier));
                return true;
            }
        }
    }

    return false;
}

FText UCharacterSheetLibrary::FormatInspectPanelText(const UDungeonCharacterSheetData* Sheet)
{
    if (Sheet == nullptr)
    {
        return FText::FromString(TEXT("No sheet"));
    }

    TArray<FString> Lines;
    Lines.Add(FString::Printf(
        TEXT("%s  ·  %s"),
        *Sheet->SheetId.ToString(),
        *ArchetypeIdToString(Sheet->ArchetypeId)));

    if (!Sheet->DisplayName.IsEmpty())
    {
        Lines.Add(Sheet->DisplayName.ToString());
    }

    if (!Sheet->Tagline.IsEmpty())
    {
        Lines.Add(FString::Printf(TEXT("Tagline: %s"), *Sheet->Tagline.ToString()));
    }

    if (!Sheet->ShortDescription.IsEmpty())
    {
        Lines.Add(Sheet->ShortDescription.ToString());
    }

    Lines.Add(TEXT(""));
    Lines.Add(TEXT("Vitals"));
    Lines.Add(FString::Printf(
        TEXT("  HP %.0f  Regen %.1f  Move %.0f"),
        Sheet->Vitals.MaxHealth,
        Sheet->Vitals.HealthRegenPerSec,
        Sheet->Vitals.MoveSpeed));
    Lines.Add(FString::Printf(
        TEXT("  Basic %.0f / %.2fs  Cleave %.0f%%"),
        Sheet->Vitals.BasicDamage,
        Sheet->Vitals.AttackPeriod,
        Sheet->Vitals.CleavePct * 100.0f));
    Lines.Add(FString::Printf(
        TEXT("  Def Basic %.0f  Ability %.0f"),
        Sheet->Vitals.BasicDefense,
        Sheet->Vitals.AbilityDefense));

    Lines.Add(TEXT(""));
    Lines.Add(TEXT("Ratings"));
    Lines.Add(FString::Printf(
        TEXT("  Basic %d  Ability %d  Durability %d  Mobility %d"),
        Sheet->Ratings.BasicDamage,
        Sheet->Ratings.AbilityDamage,
        Sheet->Ratings.Durability,
        Sheet->Ratings.Mobility));
    Lines.Add(FString::Printf(
        TEXT("  Int %d  Wis %d"),
        Sheet->Ratings.Intelligence,
        Sheet->Ratings.Wisdom));

    Lines.Add(TEXT(""));
    Lines.Add(TEXT("Abilities"));
    if (Sheet->Abilities.Num() == 0)
    {
        Lines.Add(TEXT("  —"));
    }
    else
    {
        for (const FDungeonCharacterAbilityDefinition& Ability : Sheet->Abilities)
        {
            Lines.Add(FString::Printf(
                TEXT("  %s — %s  (CD %.1fs, Rng %.0f)"),
                CharacterSheetLibraryPrivate::AbilitySlotLabel(Ability.Slot),
                *Ability.DisplayName.ToString(),
                Ability.CooldownSec,
                Ability.RangeUU));
        }
    }

    if (Sheet->StartingKnowledgeTags.Num() > 0)
    {
        Lines.Add(TEXT(""));
        Lines.Add(TEXT("Knowledges"));
        TArray<FString> KnowledgeNames;
        for (const FName& Tag : Sheet->StartingKnowledgeTags)
        {
            KnowledgeNames.Add(Tag.ToString());
        }
        Lines.Add(FString::Printf(TEXT("  %s"), *FString::Join(KnowledgeNames, TEXT(", "))));
    }

    return FText::FromString(FString::Join(Lines, TEXT("\n")));
}

bool UCharacterSheetLibrary::ToggleGalleryInspectSheet(
    UObject* WorldContextObject,
    APlayerController* PlayerController,
    AActor* SelectedActor)
{
    if (PlayerController == nullptr)
    {
        return false;
    }

    UDungeonCharacterSheetInspectWidget* ExistingWidget = nullptr;
    TArray<UUserWidget*> FoundWidgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(
        PlayerController,
        FoundWidgets,
        UDungeonCharacterSheetInspectWidget::StaticClass(),
        false);
    for (UUserWidget* Widget : FoundWidgets)
    {
        ExistingWidget = Cast<UDungeonCharacterSheetInspectWidget>(Widget);
        if (ExistingWidget != nullptr)
        {
            break;
        }
    }

    if (ExistingWidget != nullptr && ExistingWidget->IsVisible())
    {
        ExistingWidget->ClosePanel();
        return false;
    }

    if (SelectedActor == nullptr)
    {
        return false;
    }

    FName SheetId = NAME_None;
    if (!TryResolveSheetIdFromGalleryActor(SelectedActor, SheetId))
    {
        UE_LOG(LogTemp, Warning, TEXT("GalleryInspect: no SheetId for %s"), *SelectedActor->GetActorNameOrLabel());
        return false;
    }

    UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContextObject);
    if (GameInstance == nullptr)
    {
        return false;
    }

    const UCharacterSheetSubsystem* SheetSubsystem = GameInstance->GetSubsystem<UCharacterSheetSubsystem>();
    if (SheetSubsystem == nullptr)
    {
        return false;
    }

    const UDungeonCharacterSheetData* Sheet = SheetSubsystem->GetSheetById(SheetId);
    if (Sheet == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("GalleryInspect: missing sheet %s"), *SheetId.ToString());
        return false;
    }

    if (ExistingWidget == nullptr)
    {
        ExistingWidget = CreateWidget<UDungeonCharacterSheetInspectWidget>(
            PlayerController,
            UDungeonCharacterSheetInspectWidget::StaticClass());
        if (ExistingWidget == nullptr)
        {
            return false;
        }
        ExistingWidget->AddToViewport(50);
    }

    ExistingWidget->OpenForSheet(Sheet, SelectedActor);
    return true;
}
