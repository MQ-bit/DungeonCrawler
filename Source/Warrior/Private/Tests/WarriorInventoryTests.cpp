#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"

namespace
{
	// 테스트용 정의: 투구(Head), 다리(Legs), 로브(Chest, 마법사 전용), 무기(Weapon, 네이티브 무기 클래스)
	FWarriorItemInstance MakeInventoryItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}

	struct FInventoryTestRig : WarriorTests::FHeroTestRig
	{
		UHeroInventoryComponent* Inventory() const { return Hero->GetHeroInventoryComponent(); }

		bool BagHas(const FGuid& Id) const
		{
			return Inventory()->GetBagItems().ContainsByPredicate([&Id](const FWarriorItemInstance& Item) { return Item.InstanceId == Id; });
		}

		FGuid EquippedId(const FGameplayTag& SlotTag) const
		{
			const FWarriorItemInstance* Item = Equipment()->FindEquippedItem(SlotTag);
			return Item ? Item->InstanceId : FGuid();
		}

		int32 PickupCount() const
		{
			int32 Count = 0;
			for (TActorIterator<AWarriorItemPickup> It(World); It; ++It)
			{
				Count += IsValid(*It) ? 1 : 0;
			}
			return Count;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryEquipFillsMissingGuidTest, "DungeonCrawler.Inventory.EquipFillsMissingGuid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryEquipFillsMissingGuidTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	FWarriorItemInstance Helm = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	Helm.InstanceId.Invalidate();

	TestTrue(TEXT("equipped"), Rig.Equipment()->Equip(Helm));
	TestTrue(TEXT("stored copy has a guid"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Head).IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryInitializeLoadoutReturnsRejectedTest, "DungeonCrawler.Inventory.InitializeLoadoutReturnsRejected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryInitializeLoadoutReturnsRejectedTest::RunTest(const FString& Parameters)
{
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	FInventoryTestRig Rig;
	const FWarriorItemInstance Robe = MakeInventoryItem(TEXT("DA_Item_Robe_MageOnly"));
	const FWarriorItemInstance Helm = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));

	const TArray<FWarriorItemInstance> Rejected = Rig.Equipment()->InitializeLoadout({ Robe, Helm });

	if (TestEqual(TEXT("one rejected"), Rejected.Num(), 1))
	{
		TestEqual(TEXT("robe rejected"), Rejected[0].InstanceId, Robe.InstanceId);
	}
	TestEqual(TEXT("helm equipped"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Head), Helm.InstanceId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryEquipFromBagSwapsTest, "DungeonCrawler.Inventory.EquipFromBagSwapsIntoBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryEquipFromBagSwapsTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance HelmA = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance HelmB = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	Rig.Equipment()->Equip(HelmA);
	Rig.Inventory()->AddToBag(HelmB);

	TestTrue(TEXT("equip from bag"), Rig.Inventory()->EquipFromBag(HelmB.InstanceId));
	TestEqual(TEXT("B equipped"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Head), HelmB.InstanceId);
	TestEqual(TEXT("bag has one"), Rig.Inventory()->GetBagItems().Num(), 1);
	TestTrue(TEXT("A moved to bag"), Rig.BagHas(HelmA.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryRejectedEquipKeepsBagTest, "DungeonCrawler.Inventory.RejectedEquipKeepsBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryRejectedEquipKeepsBagTest::RunTest(const FString& Parameters)
{
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	FInventoryTestRig Rig;
	const FWarriorItemInstance Robe = MakeInventoryItem(TEXT("DA_Item_Robe_MageOnly"));
	Rig.Inventory()->AddToBag(Robe);

	TestFalse(TEXT("rejected"), Rig.Inventory()->EquipFromBag(Robe.InstanceId));
	TestTrue(TEXT("robe still in bag"), Rig.BagHas(Robe.InstanceId));
	TestEqual(TEXT("bag size"), Rig.Inventory()->GetBagItems().Num(), 1);
	TestNull(TEXT("chest empty"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Chest));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryUnequipToBagTest, "DungeonCrawler.Inventory.UnequipToBagMovesArmor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryUnequipToBagTest::RunTest(const FString& Parameters)
{
	AddExpectedMessage(TEXT("Unequip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	FInventoryTestRig Rig;
	const FWarriorItemInstance Helm = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance Weapon = MakeInventoryItem(TEXT("DA_Item_Weapon_Test"));
	Rig.Equipment()->Equip(Helm);
	Rig.Equipment()->Equip(Weapon);

	TestTrue(TEXT("helm unequipped"), Rig.Inventory()->UnequipToBag(WarriorGameplayTags::Item_Slot_Head));
	TestTrue(TEXT("helm in bag"), Rig.BagHas(Helm.InstanceId));
	TestNull(TEXT("head empty"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Head));

	TestFalse(TEXT("weapon slot cannot be emptied"), Rig.Inventory()->UnequipToBag(WarriorGameplayTags::Item_Slot_Weapon));
	TestEqual(TEXT("bag unchanged"), Rig.Inventory()->GetBagItems().Num(), 1);
	TestEqual(TEXT("weapon still equipped"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Weapon), Weapon.InstanceId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryDropFromBagTest, "DungeonCrawler.Inventory.DropFromBagSpawnsPickup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryDropFromBagTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance Helm = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	Rig.Inventory()->AddToBag(Helm);

	const AWarriorItemPickup* Pickup = Rig.Inventory()->DropFromBag(Helm.InstanceId);

	if (TestNotNull(TEXT("pickup spawned"), Pickup))
	{
		TestEqual(TEXT("same item"), Pickup->GetItem().InstanceId, Helm.InstanceId);
	}
	TestEqual(TEXT("bag empty"), Rig.Inventory()->GetBagItems().Num(), 0);
	TestEqual(TEXT("one pickup in world"), Rig.PickupCount(), 1);
	TestNull(TEXT("unknown id drops nothing"), Rig.Inventory()->DropFromBag(FGuid::NewGuid()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryPickupToBagAndEquipTest, "DungeonCrawler.Inventory.PickupToBagAndEquip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryPickupToBagAndEquipTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance HelmA = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance HelmB = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));

	AWarriorItemPickup* First = AWarriorItemPickup::SpawnPickup(Rig.World, HelmA, FVector(500.f, 0.f, 0.f));
	TestTrue(TEXT("taken to bag"), Rig.Inventory()->TakePickupToBag(First));
	TestTrue(TEXT("A in bag"), Rig.BagHas(HelmA.InstanceId));
	TestFalse(TEXT("first pickup gone"), IsValid(First));

	AWarriorItemPickup* Second = AWarriorItemPickup::SpawnPickup(Rig.World, HelmB, FVector(500.f, 0.f, 0.f));
	TestTrue(TEXT("equipped from pickup"), Rig.Inventory()->EquipFromPickup(Second));
	TestEqual(TEXT("B equipped"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Head), HelmB.InstanceId);
	TestFalse(TEXT("second pickup gone"), IsValid(Second));
	TestEqual(TEXT("bag still one"), Rig.Inventory()->GetBagItems().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryNearestPickupTest, "DungeonCrawler.Inventory.NearestPickupIgnoresDestroyed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryNearestPickupTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FVector Origin = Rig.Hero->GetActorLocation();
	AWarriorItemPickup* Far = AWarriorItemPickup::SpawnPickup(Rig.World, MakeInventoryItem(TEXT("DA_Item_Helm_Test")), Origin + FVector(300.f, 0.f, 0.f));
	AWarriorItemPickup* Near = AWarriorItemPickup::SpawnPickup(Rig.World, MakeInventoryItem(TEXT("DA_Item_Legs_Test")), Origin + FVector(100.f, 0.f, 0.f));
	Rig.Inventory()->RegisterNearbyPickup(Far);
	Rig.Inventory()->RegisterNearbyPickup(Near);

	TestEqual(TEXT("nearest first"), Rig.Inventory()->FindNearestPickup(), Near);
	Near->Destroy();
	TestEqual(TEXT("destroyed skipped"), Rig.Inventory()->FindNearestPickup(), Far);
	Rig.Inventory()->UnregisterNearbyPickup(Far);
	TestNull(TEXT("none left"), Rig.Inventory()->FindNearestPickup());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryCarriedItemsTest, "DungeonCrawler.Inventory.CarriedItemsIncludeEquippedAndBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryCarriedItemsTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	Rig.Equipment()->Equip(MakeInventoryItem(TEXT("DA_Item_Helm_Test")));
	Rig.Equipment()->Equip(MakeInventoryItem(TEXT("DA_Item_Legs_Test")));
	Rig.Inventory()->AddToBag(MakeInventoryItem(TEXT("DA_Item_Weapon_Test")));

	TestEqual(TEXT("equipped two plus bag one"), Rig.Inventory()->GetCarriedItems().Num(), 3);
	return true;
}

#endif
