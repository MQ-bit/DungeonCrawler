#include "Items/WarriorLoot.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemRolling.h"

namespace WarriorLoot
{
	EWarriorItemRarity RollRarity(const FWarriorRarityWeights& Weights, FRandomStream& Stream)
	{
		const TPair<EWarriorItemRarity, float> Entries[] = {
			{ EWarriorItemRarity::Common, FMath::Max(Weights.Common, 0.f) },
			{ EWarriorItemRarity::Uncommon, FMath::Max(Weights.Uncommon, 0.f) },
			{ EWarriorItemRarity::Rare, FMath::Max(Weights.Rare, 0.f) },
			{ EWarriorItemRarity::Epic, FMath::Max(Weights.Epic, 0.f) }
		};

		float Total = 0.f;
		for (const TPair<EWarriorItemRarity, float>& Entry : Entries)
		{
			Total += Entry.Value;
		}
		if (Total <= 0.f)
		{
			return EWarriorItemRarity::Common;
		}

		float Pick = Stream.FRand() * Total;
		for (const TPair<EWarriorItemRarity, float>& Entry : Entries)
		{
			if (Pick < Entry.Value)
			{
				return Entry.Key;
			}
			Pick -= Entry.Value;
		}
		// 부동소수 오차로 끝까지 온 경우: 가중치가 있는 마지막 등급
		for (int32 Index = UE_ARRAY_COUNT(Entries) - 1; Index >= 0; --Index)
		{
			if (Entries[Index].Value > 0.f)
			{
				return Entries[Index].Key;
			}
		}
		return EWarriorItemRarity::Common;
	}

	TOptional<FWarriorItemInstance> RollDrop(float DropChance, const FWarriorRarityWeights& Weights,
		TConstArrayView<FPrimaryAssetId> Pool, TConstArrayView<FWarriorAffixRangeRow> AffixRanges, FRandomStream& Stream)
	{
		if (Stream.FRand() >= DropChance)
		{
			return {};
		}
		if (Pool.IsEmpty())
		{
			UE_LOG(LogTemp, Warning, TEXT("Loot pool is empty; nothing dropped"));
			return {};
		}

		const FPrimaryAssetId& DefinitionId = Pool[Stream.RandRange(0, Pool.Num() - 1)];
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(DefinitionId);
		if (!Definition)
		{
			return {};
		}
		return WarriorItemRolling::MakeItemInstance(*Definition, RollRarity(Weights, Stream), AffixRanges, Stream);
	}
}
