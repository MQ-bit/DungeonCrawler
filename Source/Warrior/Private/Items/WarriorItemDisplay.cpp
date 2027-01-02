#include "Items/WarriorItemDisplay.h"
#include "Items/WarriorEquipLoad.h"
#include "Items/WarriorItemDefinition.h"
#include "WarriorGameplayTags.h"

namespace
{
	FString FormatDisplayNumber(float Value)
	{
		FNumberFormattingOptions Options;
		Options.MaximumFractionalDigits = 1;
		Options.UseGrouping = false;
		return FText::AsNumber(Value, &Options).ToString();
	}

	bool IsPercentStat(const FGameplayTag& StatTag)
	{
		return StatTag == WarriorGameplayTags::Stat_MovementSpeed || StatTag == WarriorGameplayTags::Stat_AttackSpeed;
	}

	TMap<FGameplayTag, float> SumStats(const UWarriorItemDefinition& Definition, const FWarriorItemInstance& Item)
	{
		TMap<FGameplayTag, float> Totals = Definition.BaseStats;
		for (const FWarriorItemAffix& Affix : Item.Affixes)
		{
			Totals.FindOrAdd(Affix.StatTag) += Affix.Value;
		}
		return Totals;
	}
}

namespace WarriorItemDisplay
{
	FLinearColor GetRarityColor(EWarriorItemRarity Rarity)
	{
		switch (Rarity)
		{
		case EWarriorItemRarity::Uncommon: return FLinearColor(0.2f, 0.8f, 0.2f);
		case EWarriorItemRarity::Rare:     return FLinearColor(0.2f, 0.4f, 1.0f);
		case EWarriorItemRarity::Epic:     return FLinearColor(0.6f, 0.2f, 0.9f);
		default:                           return FLinearColor(0.9f, 0.9f, 0.9f);
		}
	}

	FText GetRarityName(EWarriorItemRarity Rarity)
	{
		switch (Rarity)
		{
		case EWarriorItemRarity::Uncommon: return INVTEXT("고급");
		case EWarriorItemRarity::Rare:     return INVTEXT("희귀");
		case EWarriorItemRarity::Epic:     return INVTEXT("영웅");
		default:                           return INVTEXT("일반");
		}
	}

	FText GetStatLabel(const FGameplayTag& StatTag)
	{
		if (StatTag == WarriorGameplayTags::Stat_MaxHealth) return INVTEXT("최대 체력");
		if (StatTag == WarriorGameplayTags::Stat_AttackPower) return INVTEXT("공격력");
		if (StatTag == WarriorGameplayTags::Stat_DefensePower) return INVTEXT("방어력");
		if (StatTag == WarriorGameplayTags::Stat_MovementSpeed) return INVTEXT("이동 속도");
		if (StatTag == WarriorGameplayTags::Stat_AttackSpeed) return INVTEXT("공격 속도");
		return FText::FromName(StatTag.GetTagName());
	}

	FText GetSlotName(const FGameplayTag& SlotTag)
	{
		if (SlotTag == WarriorGameplayTags::Item_Slot_Head) return INVTEXT("머리");
		if (SlotTag == WarriorGameplayTags::Item_Slot_Chest) return INVTEXT("몸통");
		if (SlotTag == WarriorGameplayTags::Item_Slot_Hands) return INVTEXT("팔");
		if (SlotTag == WarriorGameplayTags::Item_Slot_Legs) return INVTEXT("다리");
		if (SlotTag == WarriorGameplayTags::Item_Slot_Shield) return INVTEXT("방패");
		if (SlotTag == WarriorGameplayTags::Item_Slot_Weapon) return INVTEXT("무기");
		return FText::FromName(SlotTag.GetTagName());
	}

	FText GetItemName(const FWarriorItemInstance& Item)
	{
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
		return Definition && !Definition->DisplayName.IsEmpty() ? Definition->DisplayName : FText::FromName(Item.DefinitionId.PrimaryAssetName);
	}

	TArray<FWarriorStatLine> GetStatLines(const FWarriorItemInstance& Item, const FWarriorItemInstance* Against)
	{
		TArray<FWarriorStatLine> Lines;
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
		if (!Definition)
		{
			return Lines;
		}
		const UWarriorItemDefinition* Other = Against ? UWarriorItemDefinition::LoadDefinition(Against->DefinitionId) : nullptr;
		const auto AddLine = [&Lines, Other](const FString& Text, float Change, const TCHAR* Unit, bool bMoreIsBetter = true)
		{
			FWarriorStatLine& Line = Lines.AddDefaulted_GetRef();
			Line.Text = FText::FromString(Text);
			if (Other && !FMath::IsNearlyZero(Change, 0.05f))
			{
				Line.Change = FText::FromString(FString::Printf(TEXT("%s %s%s"), Change > 0.f ? TEXT("▲") : TEXT("▼"), *FormatDisplayNumber(FMath::Abs(Change)), Unit));
				Line.bBetter = (Change > 0.f) == bMoreIsBetter;
			}
		};

		if (Definition->SlotTag == WarriorGameplayTags::Item_Slot_Weapon)
		{
			AddLine(FString::Printf(TEXT("기본 데미지 %s"), *FormatDisplayNumber(Definition->WeaponBaseDamage)), Definition->WeaponBaseDamage - (Other ? Other->WeaponBaseDamage : 0.f), TEXT(""));
		}

		const TMap<FGameplayTag, float> Totals = SumStats(*Definition, Item);
		const TMap<FGameplayTag, float> OtherTotals = Other ? SumStats(*Other, *Against) : TMap<FGameplayTag, float>();
		const FGameplayTag StatOrder[] = { WarriorGameplayTags::Stat_MaxHealth, WarriorGameplayTags::Stat_AttackPower, WarriorGameplayTags::Stat_DefensePower,
			WarriorGameplayTags::Stat_MovementSpeed, WarriorGameplayTags::Stat_AttackSpeed };
		for (const FGameplayTag& StatTag : StatOrder)
		{
			if (!Totals.Contains(StatTag) && !OtherTotals.Contains(StatTag))
			{
				continue;
			}
			const bool bPercent = IsPercentStat(StatTag);
			const TCHAR* Unit = bPercent ? TEXT("%") : TEXT("");
			const float Scale = bPercent ? 100.f : 1.f;
			const float Shown = Totals.FindRef(StatTag) * Scale;
			AddLine(FString::Printf(TEXT("%s %s%s%s"), *GetStatLabel(StatTag).ToString(), Shown < 0.f ? TEXT("-") : TEXT("+"), *FormatDisplayNumber(FMath::Abs(Shown)), Unit),
				Shown - OtherTotals.FindRef(StatTag) * Scale, Unit);
		}
		AddLine(FString::Printf(TEXT("무게 %s"), *FormatDisplayNumber(Definition->Weight)), Definition->Weight - (Other ? Other->Weight : 0.f), TEXT(""), false);
		return Lines;
	}

	FText DescribeStats(const FWarriorItemInstance& Item)
	{
		return FText::FromString(FString::JoinBy(GetStatLines(Item), TEXT("\n"), [](const FWarriorStatLine& Line) { return Line.Text.ToString(); }));
	}

	FText DescribeEquipLoad(float Weight)
	{
		const EWarriorEquipLoad Tier = WarriorEquipLoad::GetTier(Weight);
		const int32 Slowed = FMath::RoundToInt32((1.f - WarriorEquipLoad::GetMoveSpeedScale(Tier)) * 100.f);
		return FText::FromString(FString::Printf(TEXT("무게 %s / %s (%d%%) · %s%s"), *FormatDisplayNumber(Weight), *FormatDisplayNumber(WarriorEquipLoad::MaxWeight),
			WarriorEquipLoad::GetPercent(Weight),
			Tier == EWarriorEquipLoad::Heavy ? TEXT("무거움") : Tier == EWarriorEquipLoad::Medium ? TEXT("보통") : TEXT("가벼움"),
			Slowed > 0 ? *FString::Printf(TEXT(" · 이동 -%d%%"), Slowed) : TEXT("")));
	}
}
