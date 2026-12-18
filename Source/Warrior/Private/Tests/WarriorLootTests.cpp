#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorLoot.h"

namespace
{
	FPrimaryAssetId MakeLootId(FName DefinitionName)
	{
		return FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
	}

	FWarriorRarityWeights MakeWeights(float Common, float Uncommon, float Rare, float Epic)
	{
		FWarriorRarityWeights Weights;
		Weights.Common = Common;
		Weights.Uncommon = Uncommon;
		Weights.Rare = Rare;
		Weights.Epic = Epic;
		return Weights;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorLootDropChanceTest, "DungeonCrawler.Loot.DropChanceZeroAndOne",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorLootDropChanceTest::RunTest(const FString& Parameters)
{
	const TArray<FPrimaryAssetId> Pool = { MakeLootId(TEXT("DA_Item_Helm_Test")) };
	const FWarriorRarityWeights Weights = MakeWeights(1.f, 0.f, 0.f, 0.f);
	FRandomStream Stream(7);

	int32 NeverDrops = 0;
	int32 AlwaysDrops = 0;
	for (int32 Roll = 0; Roll < 100; ++Roll)
	{
		NeverDrops += WarriorLoot::RollDrop(0.f, Weights, Pool, {}, Stream).IsSet() ? 1 : 0;
		AlwaysDrops += WarriorLoot::RollDrop(1.f, Weights, Pool, {}, Stream).IsSet() ? 1 : 0;
	}
	TestEqual(TEXT("chance 0"), NeverDrops, 0);
	TestEqual(TEXT("chance 1"), AlwaysDrops, 100);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorLootRarityFollowsWeightsTest, "DungeonCrawler.Loot.RarityFollowsWeights",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorLootRarityFollowsWeightsTest::RunTest(const FString& Parameters)
{
	const FWarriorRarityWeights Weights = MakeWeights(70.f, 25.f, 5.f, 0.f);
	FRandomStream Stream(1234);

	constexpr int32 Rolls = 4000;
	int32 Counts[4] = {};
	for (int32 Roll = 0; Roll < Rolls; ++Roll)
	{
		++Counts[static_cast<int32>(WarriorLoot::RollRarity(Weights, Stream))];
	}

	auto Share = [](int32 Count) { return 100.f * Count / Rolls; };
	TestTrue(TEXT("common near 70%"), FMath::Abs(Share(Counts[0]) - 70.f) <= 3.f);
	TestTrue(TEXT("uncommon near 25%"), FMath::Abs(Share(Counts[1]) - 25.f) <= 3.f);
	TestTrue(TEXT("rare near 5%"), FMath::Abs(Share(Counts[2]) - 5.f) <= 3.f);
	TestEqual(TEXT("no epic"), Counts[3], 0);

	TestEqual(TEXT("zero weights fall back to common"), WarriorLoot::RollRarity(MakeWeights(0.f, 0.f, 0.f, 0.f), Stream), EWarriorItemRarity::Common);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorLootOnlyPoolDefinitionsTest, "DungeonCrawler.Loot.OnlyPoolDefinitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorLootOnlyPoolDefinitionsTest::RunTest(const FString& Parameters)
{
	const TArray<FPrimaryAssetId> Pool = { MakeLootId(TEXT("DA_Item_Helm_Test")), MakeLootId(TEXT("DA_Item_Legs_Test")) };
	const FWarriorRarityWeights Weights = MakeWeights(1.f, 1.f, 1.f, 1.f);
	FRandomStream Stream(42);

	TSet<FPrimaryAssetId> Seen;
	bool bAllInPool = true;
	for (int32 Roll = 0; Roll < 200; ++Roll)
	{
		const TOptional<FWarriorItemInstance> Drop = WarriorLoot::RollDrop(1.f, Weights, Pool, {}, Stream);
		if (!Drop.IsSet() || !Pool.Contains(Drop->DefinitionId))
		{
			bAllInPool = false;
			continue;
		}
		Seen.Add(Drop->DefinitionId);
	}
	TestTrue(TEXT("every drop comes from the pool"), bAllInPool);
	TestEqual(TEXT("both definitions appear"), Seen.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorLootEmptyPoolTest, "DungeonCrawler.Loot.EmptyPoolDropsNothing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorLootEmptyPoolTest::RunTest(const FString& Parameters)
{
	AddExpectedMessage(TEXT("Loot pool is empty"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	FRandomStream Stream(1);

	TestFalse(TEXT("nothing dropped"), WarriorLoot::RollDrop(1.f, MakeWeights(1.f, 0.f, 0.f, 0.f), {}, {}, Stream).IsSet());
	return true;
}

#endif
