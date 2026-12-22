// Copyright Epic Games, Inc. All Rights Reserved.

#include "Save/DungeonSaveSubsystem.h"

#include "Save/DungeonSaveGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

bool UDungeonSaveSubsystem::IsValidSlot(const int32 SlotIndex)
{
    return SlotIndex >= 0 && SlotIndex < MaxSlots;
}

FString UDungeonSaveSubsystem::SlotNameFor(const int32 SlotIndex)
{
    return FString::Printf(TEXT("DungeonSlot_%d"), SlotIndex);
}

bool UDungeonSaveSubsystem::SaveToSlot(const int32 SlotIndex, const FDungeonSnapshot& Snapshot, const FString& Label)
{
    if (!IsValidSlot(SlotIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::SaveToSlot - slot index %d out of range (0..%d)."), SlotIndex, MaxSlots - 1);
        return false;
    }

    UDungeonSaveGame* SaveObject = Cast<UDungeonSaveGame>(UGameplayStatics::CreateSaveGameObject(UDungeonSaveGame::StaticClass()));
    if (!SaveObject)
    {
        UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::SaveToSlot - could not create a save object."));
        return false;
    }

    SaveObject->Snapshot = Snapshot;
    SaveObject->Snapshot.Version = DungeonSnapshotVersion;
    SaveObject->SlotLabel = Label.IsEmpty() ? FString::Printf(TEXT("Slot %d"), SlotIndex + 1) : Label;
    SaveObject->SavedAtUtc = FDateTime::UtcNow();
    SaveObject->LevelName = GetWorld() ? GetWorld()->GetMapName() : FString();

    if (!UGameplayStatics::SaveGameToSlot(SaveObject, SlotNameFor(SlotIndex), SaveUserIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::SaveToSlot - write failed for '%s'."), *SlotNameFor(SlotIndex));
        return false;
    }

    OnSlotsChanged.Broadcast();
    return true;
}

bool UDungeonSaveSubsystem::LoadFromSlot(const int32 SlotIndex, FDungeonSnapshot& OutSnapshot)
{
    if (!IsValidSlot(SlotIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::LoadFromSlot - slot index %d out of range (0..%d)."), SlotIndex, MaxSlots - 1);
        return false;
    }

    const FString SlotName = SlotNameFor(SlotIndex);
    if (!UGameplayStatics::DoesSaveGameExist(SlotName, SaveUserIndex))
    {
        return false;
    }

    UDungeonSaveGame* SaveObject = Cast<UDungeonSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, SaveUserIndex));
    if (!SaveObject)
    {
        UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::LoadFromSlot - '%s' exists but could not be read."), *SlotName);
        return false;
    }

    if (SaveObject->Snapshot.Version != DungeonSnapshotVersion)
    {
        UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::LoadFromSlot - '%s' is version %d, expected %d. Ignored."),
            *SlotName, SaveObject->Snapshot.Version, DungeonSnapshotVersion);
        return false;
    }

    OutSnapshot = SaveObject->Snapshot;
    return true;
}

bool UDungeonSaveSubsystem::DoesSlotExist(const int32 SlotIndex) const
{
    if (!IsValidSlot(SlotIndex))
    {
        return false;
    }

    return UGameplayStatics::DoesSaveGameExist(SlotNameFor(SlotIndex), SaveUserIndex);
}

FString UDungeonSaveSubsystem::GetSlotSummary(const int32 SlotIndex) const
{
    if (!DoesSlotExist(SlotIndex))
    {
        return TEXT("Empty");
    }

    UDungeonSaveGame* SaveObject = Cast<UDungeonSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotNameFor(SlotIndex), SaveUserIndex));
    if (!SaveObject)
    {
        return TEXT("Unreadable");
    }

    const FString Stamp = SaveObject->SavedAtUtc.ToString(TEXT("%Y-%m-%d %H:%M"));
    return FString::Printf(TEXT("%s  -  %d rooms"), *Stamp, SaveObject->Snapshot.RoomCount);
}

void UDungeonSaveSubsystem::DeleteSlot(const int32 SlotIndex)
{
    if (!IsValidSlot(SlotIndex))
    {
        return;
    }

    UGameplayStatics::DeleteGameInSlot(SlotNameFor(SlotIndex), SaveUserIndex);
    OnSlotsChanged.Broadcast();
}

void UDungeonSaveSubsystem::CaptureInstanceGroups(const TArray<UInstancedStaticMeshComponent*>& Components, TArray<FDungeonInstanceGroup>& OutGroups)
{
    OutGroups.Reset();
    OutGroups.Reserve(Components.Num());

    for (int32 ComponentIndex = 0; ComponentIndex < Components.Num(); ++ComponentIndex)
    {
        FDungeonInstanceGroup& Group = OutGroups.AddDefaulted_GetRef();

        UInstancedStaticMeshComponent* Component = Components[ComponentIndex];
        if (!Component)
        {
            UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::CaptureInstanceGroups - component %d is null."), ComponentIndex);
            continue;
        }

        const int32 InstanceCount = Component->GetInstanceCount();
        Group.Transforms.Reserve(InstanceCount);

        for (int32 InstanceIndex = 0; InstanceIndex < InstanceCount; ++InstanceIndex)
        {
            FTransform InstanceTransform;
            if (Component->GetInstanceTransform(InstanceIndex, InstanceTransform, /*bWorldSpace*/ true))
            {
                Group.Transforms.Add(InstanceTransform);
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::CaptureInstanceGroups - component %d instance %d unreadable."), ComponentIndex, InstanceIndex);
                Group.Transforms.Add(FTransform::Identity);
            }
        }
    }
}

void UDungeonSaveSubsystem::RestoreInstanceGroups(const TArray<UInstancedStaticMeshComponent*>& Components, const TArray<FDungeonInstanceGroup>& InGroups)
{
    if (InGroups.Num() != Components.Num())
    {
        UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::RestoreInstanceGroups - %d group(s) for %d component(s); restoring what lines up."),
            InGroups.Num(), Components.Num());
    }

    for (int32 ComponentIndex = 0; ComponentIndex < Components.Num(); ++ComponentIndex)
    {
        UInstancedStaticMeshComponent* Component = Components[ComponentIndex];
        if (!Component)
        {
            UE_LOG(LogTemp, Warning, TEXT("UDungeonSaveSubsystem::RestoreInstanceGroups - component %d is null."), ComponentIndex);
            continue;
        }

        Component->ClearInstances();

        if (!InGroups.IsValidIndex(ComponentIndex))
        {
            continue;
        }

        for (const FTransform& InstanceTransform : InGroups[ComponentIndex].Transforms)
        {
            Component->AddInstance(InstanceTransform, /*bWorldSpace*/ true);
        }
    }
}
