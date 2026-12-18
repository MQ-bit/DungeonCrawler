#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Characters/WarriorHeroCharacter.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "WarriorGameplayTags.h"

namespace
{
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

	/** 임시 월드에 네이티브 주인공을 스폰한다. 블루프린트와 메시는 없다. */
	struct FHeroTestRig
	{
		UWorld* World = nullptr;
		AWarriorHeroCharacter* Hero = nullptr;

		FHeroTestRig()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Hero = World->SpawnActor<AWarriorHeroCharacter>(Params);
			Hero->GetWarriorAbilitySystemComponent()->InitAbilityActorInfo(Hero, Hero);
			Equipment()->SetClassTag(WarriorGameplayTags::Class_Warrior);
		}

		~FHeroTestRig()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		UHeroEquipmentComponent* Equipment() const { return Hero->GetHeroEquipmentComponent(); }
		UHeroCombatComponent* Combat() const { return Hero->GetHeroCombatComponent(); }

		AWarriorHeroWeapon* CarriedWeapon() const
		{
			return Cast<AWarriorHeroWeapon>(Combat()->GetCharacterCarriedWeaponByTag(WarriorGameplayTags::Player_Weapon_Axe));
		}

		int32 WeaponActorCount() const
		{
			int32 Count = 0;
			for (TActorIterator<AWarriorHeroWeapon> It(World); It; ++It)
			{
				++Count;
			}
			return Count;
		}
	};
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

#endif // WITH_DEV_AUTOMATION_TESTS
