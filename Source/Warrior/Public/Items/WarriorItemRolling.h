#pragma once

#include "CoreMinimal.h"
#include "Items/WarriorItemTypes.h"

class UWarriorItemDefinition;

namespace WarriorItemRolling
{
	int32 GetAffixCountForRarity(EWarriorItemRarity Rarity);

	/** 같은 스탯은 한 번만 붙고, 같은 시드면 같은 결과가 나온다. */
	TArray<FWarriorItemAffix> RollAffixes(EWarriorItemRarity Rarity, TConstArrayView<FWarriorAffixRangeRow> Ranges, FRandomStream& Stream);

	FWarriorItemInstance MakeItemInstance(const UWarriorItemDefinition& Definition, EWarriorItemRarity Rarity, TConstArrayView<FWarriorAffixRangeRow> Ranges, FRandomStream& Stream);
}
