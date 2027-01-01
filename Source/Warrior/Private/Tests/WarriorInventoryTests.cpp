#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMeshActor.h"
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

		FIntPoint BagCell(const FGuid& Id) const
		{
			const FWarriorBagEntry* Entry = Inventory()->GetBagEntries().FindByPredicate([&Id](const FWarriorBagEntry& Candidate) { return Candidate.Item.InstanceId == Id; });
			return Entry ? Entry->Cell : FIntPoint(INDEX_NONE, INDEX_NONE);
		}

		/** 투구로 채운 뒤 남은 틈까지 방패로 메운다. */
		void FillBagLeavingNoRoomForShield() const
		{
			FillBagWithHelms();
			for (int32 Count = 0; Count < UHeroInventoryComponent::BagColumns * UHeroInventoryComponent::BagRows; ++Count)
			{
				Inventory()->AddToBag(MakeInventoryItem(TEXT("DA_Item_Shield_Test")));
			}
		}

		void FillBagWithHelms() const
		{
			// 빈 가방이면 2×2 투구가 딱 채운다. 자리 검사가 빠지면 끝나지 않으므로 칸 수로 묶는다.
			for (int32 Count = 0; Count < UHeroInventoryComponent::BagColumns * UHeroInventoryComponent::BagRows / 4; ++Count)
			{
				Inventory()->AddToBag(MakeInventoryItem(TEXT("DA_Item_Helm_Test")));
			}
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

	TestTrue(TEXT("equip from bag"), Rig.Inventory()->EquipFromBag(HelmB.InstanceId) == EWarriorBagResult::Done);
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

	TestTrue(TEXT("rejected"), Rig.Inventory()->EquipFromBag(Robe.InstanceId) == EWarriorBagResult::Rejected);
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

	TestTrue(TEXT("helm unequipped"), Rig.Inventory()->UnequipToBag(WarriorGameplayTags::Item_Slot_Head) == EWarriorBagResult::Done);
	TestTrue(TEXT("helm in bag"), Rig.BagHas(Helm.InstanceId));
	TestNull(TEXT("head empty"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Head));

	TestTrue(TEXT("weapon slot cannot be emptied"), Rig.Inventory()->UnequipToBag(WarriorGameplayTags::Item_Slot_Weapon) == EWarriorBagResult::Rejected);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryBagPlacesItemsTest, "DungeonCrawler.Inventory.BagPlacesItemsWithoutOverlap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryBagPlacesItemsTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance First = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance Second = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	Rig.Inventory()->AddToBag(First);
	Rig.Inventory()->AddToBag(Second);

	TestEqual(TEXT("first at top left"), Rig.BagCell(First.InstanceId), FIntPoint(0, 0));
	TestEqual(TEXT("second right next to it"), Rig.BagCell(Second.InstanceId), FIntPoint(2, 0));
	TestEqual(TEXT("two 2x2 helms use eight cells"), Rig.Inventory()->GetUsedBagCells(), 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryBagBoundsTest, "DungeonCrawler.Inventory.BagRejectsOutOfBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryBagBoundsTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const UHeroInventoryComponent* Inventory = Rig.Inventory();
	const FIntPoint Size(2, 3);
	const FIntPoint LastCell(UHeroInventoryComponent::BagColumns - Size.X, UHeroInventoryComponent::BagRows - Size.Y);

	TestTrue(TEXT("bottom right corner fits"), Inventory->CanPlaceInBag(LastCell, Size));
	TestFalse(TEXT("one column too far"), Inventory->CanPlaceInBag(LastCell + FIntPoint(1, 0), Size));
	TestFalse(TEXT("one row too far"), Inventory->CanPlaceInBag(LastCell + FIntPoint(0, 1), Size));
	TestFalse(TEXT("negative column"), Inventory->CanPlaceInBag(FIntPoint(-1, 0), Size));
	TestFalse(TEXT("negative row"), Inventory->CanPlaceInBag(FIntPoint(0, -1), Size));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryFullBagTest, "DungeonCrawler.Inventory.FullBagRefusesItems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryFullBagTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	Rig.FillBagWithHelms();
	const FWarriorItemInstance Extra = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(Rig.World, Extra, FVector(500.f, 0.f, 0.f));

	TestEqual(TEXT("every cell used"), Rig.Inventory()->GetUsedBagCells(), UHeroInventoryComponent::BagColumns * UHeroInventoryComponent::BagRows);
	TestFalse(TEXT("add refused"), Rig.Inventory()->AddToBag(Extra));
	TestFalse(TEXT("pickup refused"), Rig.Inventory()->TakePickupToBag(Pickup));
	TestTrue(TEXT("pickup stays on the floor"), IsValid(Pickup));
	TestFalse(TEXT("extra not in bag"), Rig.BagHas(Extra.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryMoveInBagTest, "DungeonCrawler.Inventory.MoveInBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryMoveInBagTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance Helm = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance Blocker = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	Rig.Inventory()->AddToBag(Helm);
	Rig.Inventory()->AddToBag(Blocker);

	TestFalse(TEXT("cannot cover another item"), Rig.Inventory()->MoveInBag(Helm.InstanceId, FIntPoint(1, 0)));
	TestEqual(TEXT("stays after a refused move"), Rig.BagCell(Helm.InstanceId), FIntPoint(0, 0));
	TestTrue(TEXT("may overlap its own old cells"), Rig.Inventory()->MoveInBag(Helm.InstanceId, FIntPoint(0, 1)));
	TestEqual(TEXT("moved"), Rig.BagCell(Helm.InstanceId), FIntPoint(0, 1));
	TestFalse(TEXT("unknown id"), Rig.Inventory()->MoveInBag(FGuid::NewGuid(), FIntPoint(4, 4)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventorySwapUsesFreedCellsTest, "DungeonCrawler.Inventory.SwapUsesFreedCells",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventorySwapUsesFreedCellsTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance Worn = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	Rig.Equipment()->Equip(Worn);
	Rig.FillBagWithHelms();
	const FWarriorBagEntry Entry = Rig.Inventory()->GetBagEntries()[5];

	TestTrue(TEXT("swapped in a full bag"), Rig.Inventory()->EquipFromBag(Entry.Item.InstanceId) == EWarriorBagResult::Done);
	TestEqual(TEXT("old helm took the freed cells"), Rig.BagCell(Worn.InstanceId), Entry.Cell);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventorySwapNeedsRoomTest, "DungeonCrawler.Inventory.SwapNeedsRoomForWornItem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventorySwapNeedsRoomTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance Heavy = MakeInventoryItem(TEXT("DA_Item_Weapon_Test_Heavy"));
	const FWarriorItemInstance Light = MakeInventoryItem(TEXT("DA_Item_Weapon_Test"));
	Rig.Equipment()->Equip(Heavy);
	Rig.Inventory()->AddToBag(Light);
	Rig.FillBagWithHelms();
	const int32 Used = Rig.Inventory()->GetUsedBagCells();

	TestTrue(TEXT("no room for the wider weapon"), Rig.Inventory()->EquipFromBag(Light.InstanceId) == EWarriorBagResult::NoRoom);
	TestEqual(TEXT("heavy still equipped"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Weapon), Heavy.InstanceId);
	TestTrue(TEXT("light still in bag"), Rig.BagHas(Light.InstanceId));
	TestEqual(TEXT("bag unchanged"), Rig.Inventory()->GetUsedBagCells(), Used);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryBothHandsShieldToBagTest, "DungeonCrawler.Inventory.BothHandsWeaponSendsShieldToBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryBothHandsShieldToBagTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance OneHand = MakeInventoryItem(TEXT("DA_Item_Weapon_Test"));
	const FWarriorItemInstance Shield = MakeInventoryItem(TEXT("DA_Item_Shield_Test"));
	const FWarriorItemInstance BothHands = MakeInventoryItem(TEXT("DA_Item_Weapon_Test_BothHands"));
	Rig.Equipment()->Equip(OneHand);
	Rig.Equipment()->Equip(Shield);
	Rig.Inventory()->AddToBag(BothHands);

	TestTrue(TEXT("equipped"), Rig.Inventory()->EquipFromBag(BothHands.InstanceId) == EWarriorBagResult::Done);
	TestEqual(TEXT("both-hands weapon worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Weapon), BothHands.InstanceId);
	TestFalse(TEXT("shield slot empty"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Shield).IsValid());
	TestTrue(TEXT("old weapon in bag"), Rig.BagHas(OneHand.InstanceId));
	TestTrue(TEXT("shield in bag"), Rig.BagHas(Shield.InstanceId));
	TestNotEqual(TEXT("they do not share a cell"), Rig.BagCell(OneHand.InstanceId), Rig.BagCell(Shield.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryBothHandsNeedsShieldRoomTest, "DungeonCrawler.Inventory.BothHandsWeaponNeedsRoomForShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryBothHandsNeedsShieldRoomTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance OneHand = MakeInventoryItem(TEXT("DA_Item_Weapon_Test"));
	const FWarriorItemInstance Shield = MakeInventoryItem(TEXT("DA_Item_Shield_Test"));
	const FWarriorItemInstance BothHands = MakeInventoryItem(TEXT("DA_Item_Weapon_Test_BothHands"));
	Rig.Equipment()->Equip(OneHand);
	Rig.Equipment()->Equip(Shield);
	Rig.Inventory()->AddToBag(BothHands);
	Rig.FillBagLeavingNoRoomForShield();
	const int32 Used = Rig.Inventory()->GetUsedBagCells();

	// 이전 무기는 양손 무기가 비운 칸에 들어가지만 방패가 갈 곳이 없다
	TestTrue(TEXT("no room for the shield"), Rig.Inventory()->EquipFromBag(BothHands.InstanceId) == EWarriorBagResult::NoRoom);
	TestEqual(TEXT("one-hand weapon still worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Weapon), OneHand.InstanceId);
	TestEqual(TEXT("shield still worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Shield), Shield.InstanceId);
	TestTrue(TEXT("both-hands weapon still in bag"), Rig.BagHas(BothHands.InstanceId));
	TestEqual(TEXT("bag unchanged"), Rig.Inventory()->GetUsedBagCells(), Used);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryPickupBothHandsNeedsShieldRoomTest, "DungeonCrawler.Inventory.PickupBothHandsWeaponNeedsRoomForShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryPickupBothHandsNeedsShieldRoomTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance OneHand = MakeInventoryItem(TEXT("DA_Item_Weapon_Test"));
	const FWarriorItemInstance Shield = MakeInventoryItem(TEXT("DA_Item_Shield_Test"));
	const FWarriorItemInstance BothHands = MakeInventoryItem(TEXT("DA_Item_Weapon_Test_BothHands"));
	Rig.Equipment()->Equip(OneHand);
	Rig.Equipment()->Equip(Shield);
	Rig.FillBagLeavingNoRoomForShield();
	AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(Rig.World, BothHands, FVector(500.f, 0.f, 0.f));

	TestFalse(TEXT("not picked up"), Rig.Inventory()->EquipFromPickup(Pickup));
	TestEqual(TEXT("one-hand weapon still worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Weapon), OneHand.InstanceId);
	TestEqual(TEXT("shield still worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Shield), Shield.InstanceId);
	if (TestTrue(TEXT("pickup stays"), IsValid(Pickup)))
	{
		TestEqual(TEXT("still the both-hands weapon"), Pickup->GetItem().InstanceId, BothHands.InstanceId);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryPickupBothHandsShieldToBagTest, "DungeonCrawler.Inventory.PickupBothHandsWeaponSendsShieldToBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryPickupBothHandsShieldToBagTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance OneHand = MakeInventoryItem(TEXT("DA_Item_Weapon_Test"));
	const FWarriorItemInstance Shield = MakeInventoryItem(TEXT("DA_Item_Shield_Test"));
	const FWarriorItemInstance BothHands = MakeInventoryItem(TEXT("DA_Item_Weapon_Test_BothHands"));
	Rig.Equipment()->Equip(OneHand);
	Rig.Equipment()->Equip(Shield);
	AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(Rig.World, BothHands, FVector(500.f, 0.f, 0.f));

	TestTrue(TEXT("picked up"), Rig.Inventory()->EquipFromPickup(Pickup));
	TestEqual(TEXT("both-hands weapon worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Weapon), BothHands.InstanceId);
	TestTrue(TEXT("old weapon in bag"), Rig.BagHas(OneHand.InstanceId));
	TestTrue(TEXT("shield in bag"), Rig.BagHas(Shield.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryUnequipNeedsRoomTest, "DungeonCrawler.Inventory.UnequipNeedsRoom",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryUnequipNeedsRoomTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance Legs = MakeInventoryItem(TEXT("DA_Item_Legs_Test"));
	Rig.Equipment()->Equip(Legs);
	Rig.FillBagWithHelms();

	TestTrue(TEXT("no room"), Rig.Inventory()->UnequipToBag(WarriorGameplayTags::Item_Slot_Legs) == EWarriorBagResult::NoRoom);
	TestEqual(TEXT("still worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Legs), Legs.InstanceId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryUnequipToCellTest, "DungeonCrawler.Inventory.UnequipToChosenCell",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryUnequipToCellTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance Helm = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance Legs = MakeInventoryItem(TEXT("DA_Item_Legs_Test"));
	Rig.Equipment()->Equip(Helm);
	Rig.Equipment()->Equip(Legs);

	Rig.Inventory()->UnequipToBag(WarriorGameplayTags::Item_Slot_Head, FIntPoint(4, 3));
	Rig.Inventory()->UnequipToBag(WarriorGameplayTags::Item_Slot_Legs, FIntPoint(4, 3));
	TestEqual(TEXT("helm in the chosen cell"), Rig.BagCell(Helm.InstanceId), FIntPoint(4, 3));
	TestEqual(TEXT("legs fall back to the first free cell"), Rig.BagCell(Legs.InstanceId), FIntPoint(0, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryPickupSwapsWhenFullTest, "DungeonCrawler.Inventory.PickupSwapsWhenBagIsFull",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryPickupSwapsWhenFullTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const FWarriorItemInstance Worn = MakeInventoryItem(TEXT("DA_Item_Legs_Test"));
	const FWarriorItemInstance Found = MakeInventoryItem(TEXT("DA_Item_Legs_Test"));
	Rig.Equipment()->Equip(Worn);
	Rig.FillBagWithHelms();
	AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(Rig.World, Found, FVector(500.f, 0.f, 0.f));

	TestTrue(TEXT("equipped"), Rig.Inventory()->EquipFromPickup(Pickup));
	TestEqual(TEXT("found legs worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Legs), Found.InstanceId);
	if (TestTrue(TEXT("pickup stays"), IsValid(Pickup)))
	{
		TestEqual(TEXT("old legs on the floor"), Pickup->GetItem().InstanceId, Worn.InstanceId);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryPickupRestsOnFloorTest, "DungeonCrawler.Inventory.PickupRestsOnFloor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryPickupRestsOnFloorTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	// 던전 방 바닥은 WorldStatic이 아니다
	AStaticMeshActor* Floor = Rig.World->SpawnActor<AStaticMeshActor>(FVector(500.f, 0.f, -150.f), FRotator::ZeroRotator);
	Floor->SetMobility(EComponentMobility::Movable);
	Floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Floor->GetStaticMeshComponent()->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

	const AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(Rig.World, MakeInventoryItem(TEXT("DA_Item_Helm_Test")), FVector(500.f, 0.f, 0.f));

	const USkeletalMeshComponent* Model = Pickup->FindComponentByClass<USkeletalMeshComponent>();
	if (TestNotNull(TEXT("armor model shown"), Model))
	{
		TestEqual(TEXT("model bottom touches the floor"), Model->Bounds.GetBox().Min.Z, -100.0, 2.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInventoryPickupGlowSameBrightnessTest, "DungeonCrawler.Inventory.PickupGlowSameBrightness",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInventoryPickupGlowSameBrightnessTest::RunTest(const FString& Parameters)
{
	FInventoryTestRig Rig;
	const auto GlowBrightness = [&Rig](EWarriorItemRarity Rarity)
	{
		FWarriorItemInstance Item = MakeInventoryItem(TEXT("DA_Item_Helm_Test"));
		Item.Rarity = Rarity;
		const AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(Rig.World, Item, FVector(500.f, 0.f, 0.f));
		const UPointLightComponent* Glow = Pickup->FindComponentByClass<UPointLightComponent>();
		return Glow->Intensity * Glow->GetLightColor().GetLuminance();
	};

	const float Common = GlowBrightness(EWarriorItemRarity::Common);
	TestEqual(TEXT("uncommon glows as bright as common"), GlowBrightness(EWarriorItemRarity::Uncommon), Common, 0.01f);
	TestEqual(TEXT("rare glows as bright as common"), GlowBrightness(EWarriorItemRarity::Rare), Common, 0.01f);
	TestEqual(TEXT("epic glows as bright as common"), GlowBrightness(EWarriorItemRarity::Epic), Common, 0.01f);
	return true;
}

#endif
