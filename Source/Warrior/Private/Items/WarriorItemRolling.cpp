#include "Items/WarriorItemRolling.h"
#include "Items/WarriorItemDefinition.h"

namespace WarriorItemRolling
{
	int32 GetAffixCountForRarity(EWarriorItemRarity Rarity)
	{
		switch (Rarity)
		{
		case EWarriorItemRarity::Uncommon: return 1;
		case EWarriorItemRarity::Rare:     return 2;
		case EWarriorItemRarity::Epic:     return 3;
		default:                           return 0;
		}
	}

	TArray<FWarriorItemAffix> RollAffixes(EWarriorItemRarity Rarity, TConstArrayView<FWarriorAffixRangeRow> Ranges, FRandomStream& Stream)
	{
		TArray<const FWarriorAffixRangeRow*> Pool;
		for (const FWarriorAffixRangeRow& Row : Ranges)
		{
			if (!Row.StatTag.IsValid() || Row.MinValue > Row.MaxValue)
			{
				UE_LOG(LogTemp, Warning, TEXT("Skipping affix range row '%s' [%f, %f]: empty stat or min above max"),
					*Row.StatTag.ToString(), Row.MinValue, Row.MaxValue);
				continue;
			}
			if (Pool.ContainsByPredicate([&Row](const FWarriorAffixRangeRow* Kept) { return Kept->StatTag == Row.StatTag; }))
			{
				UE_LOG(LogTemp, Warning, TEXT("Skipping affix range row '%s': stat already has a range"), *Row.StatTag.ToString());
				continue;
			}
			Pool.Add(&Row);
		}

		const int32 Count = FMath::Min(GetAffixCountForRarity(Rarity), Pool.Num());
		TArray<FWarriorItemAffix> Affixes;
		Affixes.Reserve(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Pool.Swap(Index, Stream.RandRange(Index, Pool.Num() - 1));

			FWarriorItemAffix& Affix = Affixes.AddDefaulted_GetRef();
			Affix.StatTag = Pool[Index]->StatTag;
			Affix.Value = Stream.FRandRange(Pool[Index]->MinValue, Pool[Index]->MaxValue);
		}
		return Affixes;
	}

	FWarriorItemInstance MakeItemInstance(const UWarriorItemDefinition& Definition, EWarriorItemRarity Rarity, TConstArrayView<FWarriorAffixRangeRow> Ranges, FRandomStream& Stream)
	{
		FWarriorItemInstance Instance;
		Instance.InstanceId = FGuid::NewGuid();
		Instance.DefinitionId = Definition.GetPrimaryAssetId();
		Instance.Rarity = Rarity;
		Instance.Affixes = RollAffixes(Rarity, Ranges, Stream);
		return Instance;
	}
}
