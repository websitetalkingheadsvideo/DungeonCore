#include "Character/DungeonCharacterSheetData.h"

FPrimaryAssetId UDungeonCharacterSheetData::GetPrimaryAssetId() const
{
    return FPrimaryAssetId(TEXT("CharacterSheet"), SheetId);
}