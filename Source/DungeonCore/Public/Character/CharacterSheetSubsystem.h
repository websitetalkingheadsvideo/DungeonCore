#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Character/CharacterSheetStructs.h"

#include "CharacterSheetSubsystem.generated.h"

class UDungeonCharacterSheetData;

UCLASS()
class DUNGEONCORE_API UCharacterSheetSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    UFUNCTION(BlueprintCallable, Category = "Character")
    const UDungeonCharacterSheetData* GetSheetById(FName SheetId) const;

    UFUNCTION(BlueprintCallable, Category = "Character")
    FCharacterCombatSnapshot BuildSnapshotForSheet(FName SheetId, FCharacterSpawnPayload SpawnPayload) const;

    UFUNCTION(BlueprintCallable, Category = "Character")
    void RegisterSheet(UDungeonCharacterSheetData* Sheet);

    UFUNCTION(BlueprintCallable, Category = "Character")
    bool TryLoadSheetsFromJson(const FString& AbsoluteFilePath);

private:
    void SeedDefaultSheets();

    UPROPERTY()
    TMap<FName, TObjectPtr<UDungeonCharacterSheetData>> SheetsById;
};