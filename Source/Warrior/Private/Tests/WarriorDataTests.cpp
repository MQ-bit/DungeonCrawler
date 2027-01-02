#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Inventory/HeroInventoryComponent.h"
#include "Engine/AssetManager.h"
#include "GameModes/WarriorDungeonGameMode.h"
#include "Items/WarriorItemDefinition.h"
#include "WarriorGameplayTags.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDataLootPoolDefinitionsLoadTest, "DungeonCrawler.Data.LootPoolDefinitionsLoad",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDataLootPoolDefinitionsLoadTest::RunTest(const FString& Parameters)
{
	const TArray<FPrimaryAssetId>& Pool = GetDefault<AWarriorDungeonGameMode>()->LootSettings.ItemPool;
	TestEqual(TEXT("pool size"), Pool.Num(), 20);

	for (const FPrimaryAssetId& Id : Pool)
	{
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Id);
		if (!TestNotNull(*Id.ToString(), Definition))
		{
			continue;
		}
		TestTrue(Id.ToString() + TEXT(" has a slot"), Definition->SlotTag.IsValid());
		TestTrue(Id.ToString() + TEXT(" fits a warrior"), Definition->AllowedClasses.HasTagExact(WarriorGameplayTags::Class_Warrior));
		TestTrue(Id.ToString() + TEXT(" has a weight"), Definition->Weight > 0.f);
		TestTrue(Id.ToString() + TEXT(" slows only by weight"), Definition->BaseStats.FindRef(WarriorGameplayTags::Stat_MovementSpeed) >= 0.f);
		if (Definition->SlotTag == WarriorGameplayTags::Item_Slot_Weapon)
		{
			TestFalse(Id.ToString() + TEXT(" has a weapon class"), Definition->WeaponClass.IsNull());
		}
		if (Definition->SlotTag == WarriorGameplayTags::Item_Slot_Shield)
		{
			TestFalse(Id.ToString() + TEXT(" has a shield mesh"), Definition->ShieldMesh.IsNull());
		}
		// 줍는 아이템은 ArmorParts를 모두 그려서, 몸통에 건틀릿이 남으면 바닥의 흉갑에 장갑이 붙어 보인다
		if (Definition->SlotTag == WarriorGameplayTags::Item_Slot_Chest || Definition->SlotTag == WarriorGameplayTags::Item_Slot_Hands)
		{
			TestEqual(Id.ToString() + TEXT(" has one armor part"), Definition->ArmorParts.Num(), 1);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDataItemsFitBagTest, "DungeonCrawler.Data.ItemsFitBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDataItemsFitBagTest::RunTest(const FString& Parameters)
{
	TArray<FPrimaryAssetId> Ids;
	UAssetManager::Get().GetPrimaryAssetIdList(UWarriorItemDefinition::ItemAssetType, Ids);
	TestTrue(TEXT("definitions found"), Ids.Num() > 13);
	for (const FPrimaryAssetId& Id : Ids)
	{
		if (const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Id))
		{
			const FIntPoint Size = Definition->BagSize;
			TestTrue(Id.ToString() + TEXT(" has its own size"), Size.X > 0 && Size.Y > 0 && Size.X * Size.Y > 1);
			TestTrue(Id.ToString() + TEXT(" fits an empty bag"), Size.X <= UHeroInventoryComponent::BagColumns && Size.Y <= UHeroInventoryComponent::BagRows);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDataTestItemsNeverCookTest, "DungeonCrawler.Data.TestItemsNeverCook",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDataTestItemsNeverCookTest::RunTest(const FString& Parameters)
{
	const UAssetManager& AssetManager = UAssetManager::Get();
	for (const TCHAR* Name : { TEXT("DA_Item_Helm_Test"), TEXT("DA_Item_Hands_Test"), TEXT("DA_Item_Legs_Test"), TEXT("DA_Item_Robe_MageOnly"), TEXT("DA_Item_Weapon_Test"), TEXT("DA_Item_Weapon_Test_Heavy") })
	{
		const FPrimaryAssetId Id(UWarriorItemDefinition::ItemAssetType, Name);
		TestTrue(Id.ToString() + TEXT(" never cooks"), AssetManager.GetPrimaryAssetRules(Id).CookRule == EPrimaryAssetCookRule::NeverCook);
	}
	for (const FPrimaryAssetId& Id : GetDefault<AWarriorDungeonGameMode>()->LootSettings.ItemPool)
	{
		TestTrue(Id.ToString() + TEXT(" always cooks"), AssetManager.GetPrimaryAssetRules(Id).CookRule == EPrimaryAssetCookRule::AlwaysCook);
	}
	return true;
}

#endif
