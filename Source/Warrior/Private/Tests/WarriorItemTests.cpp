#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/WarriorItemTypes.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemRolling.h"
#include "WarriorGameplayTags.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

namespace
{
	FWarriorAffixRangeRow MakeRange(const FGameplayTag& StatTag, float MinValue, float MaxValue)
	{
		FWarriorAffixRangeRow Row;
		Row.StatTag = StatTag;
		Row.MinValue = MinValue;
		Row.MaxValue = MaxValue;
		return Row;
	}

	TArray<FWarriorAffixRangeRow> MakeFiveRanges()
	{
		return {
			MakeRange(WarriorGameplayTags::Stat_MaxHealth, 5.f, 20.f),
			MakeRange(WarriorGameplayTags::Stat_AttackPower, 1.f, 5.f),
			MakeRange(WarriorGameplayTags::Stat_DefensePower, 2.f, 10.f),
			MakeRange(WarriorGameplayTags::Stat_MovementSpeed, 0.02f, 0.06f),
			MakeRange(WarriorGameplayTags::Stat_AttackSpeed, 0.03f, 0.08f)
		};
	}

	const FWarriorAffixRangeRow* FindRange(const TArray<FWarriorAffixRangeRow>& Ranges, const FGameplayTag& StatTag)
	{
		return Ranges.FindByPredicate([&StatTag](const FWarriorAffixRangeRow& Row) { return Row.StatTag == StatTag; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemAffixCountByRarityTest, "DungeonCrawler.Items.AffixCountByRarity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemAffixCountByRarityTest::RunTest(const FString& Parameters)
{
	const TArray<FWarriorAffixRangeRow> Ranges = MakeFiveRanges();
	FRandomStream Stream(1);

	TestEqual(TEXT("Common"), WarriorItemRolling::RollAffixes(EWarriorItemRarity::Common, Ranges, Stream).Num(), 0);
	TestEqual(TEXT("Uncommon"), WarriorItemRolling::RollAffixes(EWarriorItemRarity::Uncommon, Ranges, Stream).Num(), 1);
	TestEqual(TEXT("Rare"), WarriorItemRolling::RollAffixes(EWarriorItemRarity::Rare, Ranges, Stream).Num(), 2);
	TestEqual(TEXT("Epic"), WarriorItemRolling::RollAffixes(EWarriorItemRarity::Epic, Ranges, Stream).Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemNoDuplicateStatsTest, "DungeonCrawler.Items.NoDuplicateStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemNoDuplicateStatsTest::RunTest(const FString& Parameters)
{
	const TArray<FWarriorAffixRangeRow> Ranges = MakeFiveRanges();

	for (int32 Seed = 0; Seed < 100; ++Seed)
	{
		FRandomStream Stream(Seed);
		const TArray<FWarriorItemAffix> Affixes = WarriorItemRolling::RollAffixes(EWarriorItemRarity::Epic, Ranges, Stream);

		TSet<FGameplayTag> SeenTags;
		for (const FWarriorItemAffix& Affix : Affixes)
		{
			SeenTags.Add(Affix.StatTag);
		}

		if (!TestEqual(FString::Printf(TEXT("Seed %d affix count"), Seed), Affixes.Num(), 3)
			|| !TestEqual(FString::Printf(TEXT("Seed %d distinct stats"), Seed), SeenTags.Num(), Affixes.Num()))
		{
			break;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemValuesInRangeTest, "DungeonCrawler.Items.ValuesInRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemValuesInRangeTest::RunTest(const FString& Parameters)
{
	const TArray<FWarriorAffixRangeRow> Ranges = MakeFiveRanges();

	for (int32 Seed = 0; Seed < 100; ++Seed)
	{
		FRandomStream Stream(Seed);
		const TArray<FWarriorItemAffix> Affixes = WarriorItemRolling::RollAffixes(EWarriorItemRarity::Epic, Ranges, Stream);
		if (!TestEqual(FString::Printf(TEXT("Seed %d affix count"), Seed), Affixes.Num(), 3))
		{
			break;
		}

		for (const FWarriorItemAffix& Affix : Affixes)
		{
			const FWarriorAffixRangeRow* Range = FindRange(Ranges, Affix.StatTag);
			if (!TestNotNull(TEXT("Affix stat comes from the ranges"), Range))
			{
				return true;
			}
			TestTrue(FString::Printf(TEXT("Seed %d %s within range"), Seed, *Affix.StatTag.ToString()),
				Affix.Value >= Range->MinValue && Affix.Value <= Range->MaxValue);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemSameSeedSameResultTest, "DungeonCrawler.Items.SameSeedSameResult",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemSameSeedSameResultTest::RunTest(const FString& Parameters)
{
	const TArray<FWarriorAffixRangeRow> Ranges = MakeFiveRanges();
	FRandomStream StreamA(42);
	FRandomStream StreamB(42);

	const TArray<FWarriorItemAffix> First = WarriorItemRolling::RollAffixes(EWarriorItemRarity::Epic, Ranges, StreamA);
	const TArray<FWarriorItemAffix> Second = WarriorItemRolling::RollAffixes(EWarriorItemRarity::Epic, Ranges, StreamB);

	if (!TestEqual(TEXT("Affix count"), First.Num(), 3) || !TestEqual(TEXT("Same count"), Second.Num(), First.Num()))
	{
		return true;
	}
	for (int32 Index = 0; Index < First.Num(); ++Index)
	{
		TestTrue(FString::Printf(TEXT("Affix %d stat"), Index), Second[Index].StatTag == First[Index].StatTag);
		TestEqual(FString::Printf(TEXT("Affix %d value"), Index), Second[Index].Value, First[Index].Value);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemPoolSmallerThanCountTest, "DungeonCrawler.Items.PoolSmallerThanCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemPoolSmallerThanCountTest::RunTest(const FString& Parameters)
{
	const TArray<FWarriorAffixRangeRow> Ranges = {
		MakeRange(WarriorGameplayTags::Stat_MaxHealth, 5.f, 20.f),
		MakeRange(WarriorGameplayTags::Stat_AttackPower, 1.f, 5.f)
	};
	FRandomStream Stream(7);

	TestEqual(TEXT("Epic with two rows"), WarriorItemRolling::RollAffixes(EWarriorItemRarity::Epic, Ranges, Stream).Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemInvalidRowsSkippedTest, "DungeonCrawler.Items.InvalidRowsSkipped",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemInvalidRowsSkippedTest::RunTest(const FString& Parameters)
{
	const TArray<FWarriorAffixRangeRow> Ranges = {
		MakeRange(WarriorGameplayTags::Stat_MaxHealth, 5.f, 20.f),
		MakeRange(WarriorGameplayTags::Stat_MaxHealth, 30.f, 40.f),
		MakeRange(FGameplayTag(), 1.f, 2.f),
		MakeRange(WarriorGameplayTags::Stat_AttackPower, 5.f, 1.f),
		MakeRange(WarriorGameplayTags::Stat_DefensePower, 2.f, 10.f)
	};
	AddExpectedMessage(TEXT("Skipping affix range row"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);

	FRandomStream Stream(3);
	const TArray<FWarriorItemAffix> Affixes = WarriorItemRolling::RollAffixes(EWarriorItemRarity::Epic, Ranges, Stream);

	if (TestEqual(TEXT("Only the two usable stats are rolled"), Affixes.Num(), 2))
	{
		for (const FWarriorItemAffix& Affix : Affixes)
		{
			const bool bMaxHealth = Affix.StatTag == WarriorGameplayTags::Stat_MaxHealth;
			TestTrue(TEXT("Stat is MaxHealth or DefensePower"), bMaxHealth || Affix.StatTag == WarriorGameplayTags::Stat_DefensePower);
			if (bMaxHealth)
			{
				TestTrue(TEXT("The first MaxHealth row wins"), Affix.Value >= 5.f && Affix.Value <= 20.f);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemMakeItemInstanceTest, "DungeonCrawler.Items.MakeItemInstance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemMakeItemInstanceTest::RunTest(const FString& Parameters)
{
	UWarriorItemDefinition* Definition = NewObject<UWarriorItemDefinition>(GetTransientPackage(),
		MakeUniqueObjectName(GetTransientPackage(), UWarriorItemDefinition::StaticClass(), TEXT("DA_Item_Test")));
	const TArray<FWarriorAffixRangeRow> Ranges = MakeFiveRanges();
	FRandomStream Stream(5);

	const FWarriorItemInstance Instance = WarriorItemRolling::MakeItemInstance(*Definition, EWarriorItemRarity::Rare, Ranges, Stream);

	TestTrue(TEXT("Instance is valid"), Instance.IsValid());
	TestTrue(TEXT("InstanceId is set"), Instance.InstanceId.IsValid());
	TestTrue(TEXT("DefinitionId points at the definition"), Instance.DefinitionId == Definition->GetPrimaryAssetId());
	TestTrue(TEXT("DefinitionId uses the item asset type"), Instance.DefinitionId.PrimaryAssetType == UWarriorItemDefinition::ItemAssetType);
	TestTrue(TEXT("Rarity"), Instance.Rarity == EWarriorItemRarity::Rare);
	TestEqual(TEXT("Rare affix count"), Instance.Affixes.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemEquippableByClassTest, "DungeonCrawler.Items.EquippableByClass",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemEquippableByClassTest::RunTest(const FString& Parameters)
{
	UWarriorItemDefinition* Robe = NewObject<UWarriorItemDefinition>();
	Robe->AllowedClasses.AddTag(WarriorGameplayTags::Class_Mage);

	TestFalse(TEXT("Warrior cannot equip a mage-only item"), Robe->IsEquippableBy(WarriorGameplayTags::Class_Warrior));
	TestTrue(TEXT("Mage can equip a mage-only item"), Robe->IsEquippableBy(WarriorGameplayTags::Class_Mage));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemMissingDefinitionReturnsNullTest, "DungeonCrawler.Items.MissingDefinitionReturnsNull",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemMissingDefinitionReturnsNullTest::RunTest(const FString& Parameters)
{
	AddExpectedMessage(TEXT("Item definition not found"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

	const FPrimaryAssetId MissingId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_DoesNotExist"));
	TestNull(TEXT("Missing definition"), UWarriorItemDefinition::LoadDefinition(MissingId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorItemSaveRoundTripTest, "DungeonCrawler.Items.SaveRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorItemSaveRoundTripTest::RunTest(const FString& Parameters)
{
	FWarriorItemInstance Original;
	Original.InstanceId = FGuid::NewGuid();
	Original.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Axe_Starter"));
	Original.Rarity = EWarriorItemRarity::Epic;
	for (const FWarriorAffixRangeRow& Range : MakeFiveRanges())
	{
		if (Original.Affixes.Num() == 3)
		{
			break;
		}
		FWarriorItemAffix& Affix = Original.Affixes.AddDefaulted_GetRef();
		Affix.StatTag = Range.StatTag;
		Affix.Value = Range.MaxValue;
	}

	// UGameplayStatics::SaveGameToMemory와 같은 아카이브로 직렬화한다.
	TArray<uint8> Bytes;
	{
		FMemoryWriter Writer(Bytes, true);
		FObjectAndNameAsStringProxyArchive Archive(Writer, false);
		FWarriorItemInstance::StaticStruct()->SerializeItem(Archive, &Original, nullptr);
	}

	FWarriorItemInstance Loaded;
	{
		FMemoryReader Reader(Bytes, true);
		FObjectAndNameAsStringProxyArchive Archive(Reader, true);
		FWarriorItemInstance::StaticStruct()->SerializeItem(Archive, &Loaded, nullptr);
	}

	TestTrue(TEXT("InstanceId"), Loaded.InstanceId == Original.InstanceId);
	TestTrue(TEXT("DefinitionId"), Loaded.DefinitionId == Original.DefinitionId);
	TestTrue(TEXT("Rarity"), Loaded.Rarity == Original.Rarity);
	if (TestEqual(TEXT("Affix count"), Loaded.Affixes.Num(), Original.Affixes.Num()))
	{
		for (int32 Index = 0; Index < Original.Affixes.Num(); ++Index)
		{
			TestTrue(FString::Printf(TEXT("Affix %d stat"), Index), Loaded.Affixes[Index].StatTag == Original.Affixes[Index].StatTag);
			TestEqual(FString::Printf(TEXT("Affix %d value"), Index), Loaded.Affixes[Index].Value, Original.Affixes[Index].Value);
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
