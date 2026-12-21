#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Items/WarriorItemDefinition.h"
#include "Tests/WarriorTestRig.h"
#include "WarriorGameplayTags.h"

namespace
{
	using WarriorTests::FHeroTestRig;

	// Content/Items/Definitions의 테스트용 무기: 네이티브 AWarriorHeroWeapon을 쓰고 데미지는 20과 30
	const TCHAR* TestWeaponName = TEXT("DA_Item_Weapon_Test");
	const TCHAR* TestHeavyWeaponName = TEXT("DA_Item_Weapon_Test_Heavy");

	FWarriorItemInstance MakeWeaponItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSpawnsHolsteredTest, "DungeonCrawler.Weapon.WeaponItemSpawnsHolsteredWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSpawnsHolsteredTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;

	TestTrue(TEXT("Equip weapon item"), Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName)));

	const AWarriorHeroWeapon* Weapon = Rig.CarriedWeapon();
	if (!TestNotNull(TEXT("Weapon registered as carried"), Weapon))
	{
		return true;
	}
	TestEqual(TEXT("ItemBaseDamage from the definition"), Weapon->ItemBaseDamage, 20.f);
	TestTrue(TEXT("Owned by the hero"), Weapon->GetOwner() == Rig.Hero && Weapon->GetInstigator() == Rig.Hero);
	TestTrue(TEXT("Attached to the hero"), Weapon->GetAttachParentActor() == Rig.Hero);
	TestFalse(TEXT("Holstered, not drawn"), Rig.Combat()->CurrentEquippedWeaponTag.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponDamageFromItemTest, "DungeonCrawler.Weapon.WeaponDamageComesFromItem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponDamageFromItemTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));
	if (!TestNotNull(TEXT("Weapon carried"), Rig.CarriedWeapon()))
	{
		return true;
	}
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;

	TestEqual(TEXT("Damage at any level is the item's"), Rig.Combat()->GetHeroCurrentEquippWeaponDamageAtLevel(3.f), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwapHolsteredTest, "DungeonCrawler.Weapon.SwapWhileHolsteredReplacesActor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwapHolsteredTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));
	const AWarriorHeroWeapon* OldWeapon = Rig.CarriedWeapon();

	TestTrue(TEXT("Swap to the heavy weapon"), Rig.Equipment()->Equip(MakeWeaponItem(TestHeavyWeaponName)));

	const AWarriorHeroWeapon* NewWeapon = Rig.CarriedWeapon();
	if (!TestNotNull(TEXT("New weapon carried"), NewWeapon))
	{
		return true;
	}
	TestTrue(TEXT("A new actor"), NewWeapon != OldWeapon);
	TestFalse(TEXT("Old actor destroyed"), IsValid(OldWeapon));
	TestEqual(TEXT("One weapon actor in the world"), Rig.WeaponActorCount(), 1);
	TestEqual(TEXT("Heavy damage"), NewWeapon->ItemBaseDamage, 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwapDrawnTest, "DungeonCrawler.Weapon.SwapWhileDrawnRejected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwapDrawnTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));
	const AWarriorHeroWeapon* DrawnWeapon = Rig.CarriedWeapon();
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;

	TestFalse(TEXT("Swap rejected while drawn"), Rig.Equipment()->Equip(MakeWeaponItem(TestHeavyWeaponName)));
	TestTrue(TEXT("Still the same weapon"), Rig.CarriedWeapon() == DrawnWeapon);
	TestEqual(TEXT("Still one weapon actor"), Rig.WeaponActorCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSlotKeptTest, "DungeonCrawler.Weapon.WeaponSlotCannotBeEmptied",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSlotKeptTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AddExpectedMessage(TEXT("Unequip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));

	TestFalse(TEXT("Weapon slot stays filled"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Weapon));
	TestNotNull(TEXT("Weapon still carried"), Rig.CarriedWeapon());
	TestNotNull(TEXT("Weapon item still equipped"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Weapon));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponUnregisterTest, "DungeonCrawler.Weapon.UnregisterClearsCurrentWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponUnregisterTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Rig.Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon, true);

	Rig.Combat()->UnregisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe);

	TestNull(TEXT("Removed from the carried map"), Rig.Combat()->GetCharacterCarriedWeaponByTag(WarriorGameplayTags::Player_Weapon_Axe));
	TestFalse(TEXT("Current weapon tag cleared"), Rig.Combat()->CurrentEquippedWeaponTag.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponHolsterOffsetTest, "DungeonCrawler.Weapon.HolsterUsesSocketAndOffset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponHolsterOffsetTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("pelvis");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));

	// 손에 쥔 상태(다른 소켓, 오프셋 없음)에서 넣어도 넣는 자리로 돌아가야 한다
	Weapon->AttachToComponent(Rig.Hero->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("AxeRightHandSocket"));
	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	TestEqual(TEXT("holster socket"), Weapon->GetRootComponent()->GetAttachSocketName(), FName(TEXT("pelvis")));
	TestTrue(TEXT("holster offset location"), Weapon->GetRootComponent()->GetRelativeLocation().Equals(FVector(11.f, 15.f, -15.f), 0.01f));
	TestTrue(TEXT("holster offset rotation"), Weapon->GetRootComponent()->GetRelativeRotation().Equals(FRotator(10.f, 20.f, 30.f), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponScabbardStaysTest, "DungeonCrawler.Weapon.ScabbardStaysAtHolster",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponScabbardStaysTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("pelvis");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));
	UStaticMeshComponent* Scabbard = Weapon->GetScabbardMesh();
	Scabbard->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Scabbard->SetRelativeLocation(FVector(0.f, 0.f, 30.f));

	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	const FVector SheathedLocation = Scabbard->GetComponentLocation();

	// 칼을 손으로 옮겨도 칼집은 넣어 둔 자리에 남아야 한다
	Weapon->AttachToComponent(Rig.Hero->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("AxeRightHandSocket"));
	TestTrue(TEXT("scabbard parent is the body"), Scabbard->GetAttachParent() == Rig.Hero->GetMesh());
	TestEqual(TEXT("scabbard socket"), Scabbard->GetAttachSocketName(), FName(TEXT("pelvis")));
	TestTrue(TEXT("scabbard did not move"), Scabbard->GetComponentLocation().Equals(SheathedLocation, 0.01f));

	// 다시 넣어도 칼집 자리는 그대로다
	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	TestTrue(TEXT("scabbard unchanged after re-holster"), Scabbard->GetComponentLocation().Equals(SheathedLocation, 0.01f));

	// 칼집 메시가 없는 무기(도끼)는 칼집이 무기를 따라다닌다
	AWarriorHeroWeapon* Axe = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Axe->AttachToHolster(Rig.Hero->GetMesh());
	TestTrue(TEXT("empty scabbard stays on the weapon"), Axe->GetScabbardMesh()->GetAttachParent() == Axe->GetRootComponent());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponDrawnOnVisibleHandTest, "DungeonCrawler.Weapon.DrawnWeaponFollowsVisibleHand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponDrawnOnVisibleHandTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	// 강의 메시는 숨어 있으므로 꺼낸 무기는 보이는 Dark Knight 손뼈를 따라야 주먹과 맞는다
	Rig.Hero->AttachWeaponToHand(Weapon);

	const FWarriorVisibleAttachPoint& Hand = Rig.Hero->VisibleAttachPoints.FindChecked(TEXT("AxeRightHandSocket"));
	TestTrue(TEXT("parent is the visible leader mesh"), Weapon->GetRootComponent()->GetAttachParent() == Rig.Hero->GetAppearanceLeaderMesh());
	TestEqual(TEXT("hand bone"), Weapon->GetRootComponent()->GetAttachSocketName(), Hand.Bone);
	TestTrue(TEXT("hand offset location"), Weapon->GetRootComponent()->GetRelativeLocation().Equals(Hand.Offset.GetLocation(), 0.01f));
	TestTrue(TEXT("hand offset rotation"), Weapon->GetRootComponent()->GetRelativeRotation().Equals(Hand.Offset.Rotator(), 0.01f));

	// 보이는 몸에 자리가 없는 넣는 소켓(pelvis)은 숨은 메시로 돌아간다
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("pelvis");
	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	TestTrue(TEXT("unmapped holster stays on the hidden mesh"), Weapon->GetRootComponent()->GetAttachParent() == Rig.Hero->GetMesh());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponHolsterOnVisibleBackTest, "DungeonCrawler.Weapon.HolsteredWeaponFollowsVisibleBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponHolsterOnVisibleBackTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("AxeBackSocket");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));
	UStaticMeshComponent* Scabbard = Weapon->GetScabbardMesh();
	Scabbard->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));

	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	const FWarriorVisibleAttachPoint& Back = Rig.Hero->VisibleAttachPoints.FindChecked(TEXT("AxeBackSocket"));
	TestTrue(TEXT("parent is the visible leader mesh"), Weapon->GetRootComponent()->GetAttachParent() == Rig.Hero->GetAppearanceLeaderMesh());
	TestEqual(TEXT("back bone"), Weapon->GetRootComponent()->GetAttachSocketName(), Back.Bone);
	TestTrue(TEXT("holster offset over the back point"), Weapon->GetRootComponent()->GetRelativeLocation().Equals((Weapon->HeroWeaponData.HolsteredOffset * Back.Offset).GetLocation(), 0.01f));
	TestTrue(TEXT("scabbard stays on the same visible bone"), Scabbard->GetAttachParent() == Rig.Hero->GetAppearanceLeaderMesh() && Scabbard->GetAttachSocketName() == Back.Bone);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
