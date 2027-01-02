#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Inventory/HeroInventoryComponent.h"
#include "Items/WarriorStash.h"
#include "Kismet/GameplayStatics.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Tests/WarriorTestAbilities.h"
#include "Tests/WarriorTestRig.h"

namespace
{
	const TCHAR* PotionTestSlot = TEXT("DungeonCrawlerPotionTestSlot");

	struct FPotionTestSlotGuard
	{
		FPotionTestSlotGuard() { UGameplayStatics::DeleteGameInSlot(PotionTestSlot, 0); }
		~FPotionTestSlotGuard() { UGameplayStatics::DeleteGameInSlot(PotionTestSlot, 0); }
	};

	UWarriorStash* LoadPotionStash()
	{
		UWarriorStash* Stash = NewObject<UWarriorStash>();
		Stash->LoadFromSlot(PotionTestSlot);
		return Stash;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorPotionBeltTest, "DungeonCrawler.Potion.BeltHoldsThreePerType",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorPotionBeltTest::RunTest(const FString& Parameters)
{
	UHeroInventoryComponent* Inventory = NewObject<UHeroInventoryComponent>();
	TestFalse(TEXT("nothing to remove"), Inventory->RemovePotion(EWarriorPotionType::Health));
	for (int32 i = 0; i < UHeroInventoryComponent::MaxPotionsPerType; ++i)
	{
		TestTrue(TEXT("room on the belt"), Inventory->AddPotion(EWarriorPotionType::Health));
	}
	TestFalse(TEXT("fourth health potion refused"), Inventory->AddPotion(EWarriorPotionType::Health));
	TestTrue(TEXT("other type has its own room"), Inventory->AddPotion(EWarriorPotionType::Mana));
	TestEqual(TEXT("health count"), Inventory->GetPotionCount(EWarriorPotionType::Health), 3);
	TestTrue(TEXT("remove"), Inventory->RemovePotion(EWarriorPotionType::Health));
	TestEqual(TEXT("after remove"), Inventory->GetPotionCount(EWarriorPotionType::Health), 2);

	Inventory->SetPotions({ { EWarriorPotionType::Health, 7 }, { EWarriorPotionType::Mana, 1 } });
	TestEqual(TEXT("set clamps to max"), Inventory->GetPotionCount(EWarriorPotionType::Health), 3);
	TestEqual(TEXT("set mana"), Inventory->GetPotionCount(EWarriorPotionType::Mana), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashPotionsTest, "DungeonCrawler.Potion.StashPacksAndReturnsPotions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashPotionsTest::RunTest(const FString& Parameters)
{
	FPotionTestSlotGuard Guard;
	UWarriorStash* Stash = LoadPotionStash();
	Stash->AddPotions({ { EWarriorPotionType::Health, 5 }, { EWarriorPotionType::Mana, 1 } });

	const TMap<EWarriorPotionType, int32> Taken = Stash->TakePotionsForRun(3);
	TestEqual(TEXT("takes up to 3 health"), Taken.FindRef(EWarriorPotionType::Health), 3);
	TestEqual(TEXT("takes the 1 mana"), Taken.FindRef(EWarriorPotionType::Mana), 1);
	TestEqual(TEXT("2 health left"), Stash->GetPotionCount(EWarriorPotionType::Health), 2);
	TestEqual(TEXT("0 mana left"), Stash->GetPotionCount(EWarriorPotionType::Mana), 0);

	Stash->CompleteRun(false, {}, { { EWarriorPotionType::Health, 3 } });
	TestEqual(TEXT("death keeps stash as is"), Stash->GetPotionCount(EWarriorPotionType::Health), 2);
	Stash->CompleteRun(true, {}, { { EWarriorPotionType::Health, 2 }, { EWarriorPotionType::Mana, 1 } });
	TestEqual(TEXT("extraction returns health"), Stash->GetPotionCount(EWarriorPotionType::Health), 4);
	TestEqual(TEXT("extraction returns mana"), Stash->GetPotionCount(EWarriorPotionType::Mana), 1);

	const UWarriorStash* Reloaded = LoadPotionStash();
	TestEqual(TEXT("saved health"), Reloaded->GetPotionCount(EWarriorPotionType::Health), 4);
	TestEqual(TEXT("saved mana"), Reloaded->GetPotionCount(EWarriorPotionType::Mana), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorHealthPotionEffectTest, "DungeonCrawler.Potion.HealthPotionHealsFortyPercentOverFiveSeconds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorHealthPotionEffectTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	UAbilitySystemComponent* ASC = Rig.Hero->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Rig.Hero, Rig.Hero);
	ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 200.f);
	ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 50.f);
	ASC->ApplyGameplayEffectToSelf(GetDefault<UGE_PotionHealth>(), 1.f, ASC->MakeEffectContext());
	const auto Health = [ASC] { return ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentHealthAttribute()); };

	TestEqual(TEXT("nothing on the first frame"), Health(), 50.f);
	WarriorTests::AdvanceTimers(Rig.World, 2.5f);
	TestEqual(TEXT("8% per second"), Health(), 82.f);
	WarriorTests::AdvanceTimers(Rig.World, 4.5f);
	TestEqual(TEXT("40% in total"), Health(), 130.f);
	TestEqual(TEXT("effect gone"), ASC->GetActiveEffects(FGameplayEffectQuery()).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDrinkPotionTest, "DungeonCrawler.Potion.DrinkUsesPotionAndHitKeepsIt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDrinkPotionTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	UAbilitySystemComponent* ASC = Rig.Hero->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Rig.Hero, Rig.Hero);
	ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxManaAttribute(), 100.f);
	ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentManaAttribute(), 10.f);
	UHeroInventoryComponent* Belt = Rig.Hero->GetHeroInventoryComponent();
	const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestDrinkManaAbility::StaticClass()));

	TestFalse(TEXT("no potion, no drink"), ASC->TryActivateAbility(Handle));
	Belt->AddPotion(EWarriorPotionType::Mana);

	TestTrue(TEXT("starts drinking"), ASC->TryActivateAbility(Handle));
	TestTrue(TEXT("drinking status"), ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Drinking));
	// 마시는 도중 판이 끝나 허리띠가 창고로 가도 같은 포션이 효과와 창고에 둘 다 남지 않게
	TestEqual(TEXT("off the belt while drinking"), Belt->GetPotionCount(EWarriorPotionType::Mana), 0);
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Rig.Hero, WarriorGameplayTags::Shared_Event_HitReact, FGameplayEventData());
	TestFalse(TEXT("hit stops drinking"), ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Drinking));
	TestEqual(TEXT("potion kept"), Belt->GetPotionCount(EWarriorPotionType::Mana), 1);

	TestTrue(TEXT("drinks again"), ASC->TryActivateAbility(Handle));
	WarriorTests::AdvanceTimers(Rig.World, 1.5f);
	TestEqual(TEXT("potion used"), Belt->GetPotionCount(EWarriorPotionType::Mana), 0);
	TestEqual(TEXT("mana +50"), ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute()), 60.f);
	TestFalse(TEXT("done drinking"), ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Drinking));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDrinkHidesWeaponTest, "DungeonCrawler.Potion.DrinkMotionHidesDrawnWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDrinkHidesWeaponTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	UAbilitySystemComponent* ASC = Rig.Hero->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Rig.Hero, Rig.Hero);
	AWarriorHeroWeapon* Weapon = Rig.CarriedWeapon();
	if (!Weapon)
	{
		Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
		Rig.Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon);
	}
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
	Rig.Hero->GetHeroInventoryComponent()->AddPotion(EWarriorPotionType::Mana);

	TestTrue(TEXT("starts drinking"), ASC->TryActivateAbility(ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestDrinkMotionAbility::StaticClass()))));
	TestTrue(TEXT("weapon hidden while drinking"), Weapon->IsHidden());
	const auto CountBottles = [&Rig]()
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(Rig.Hero);
		return Meshes.FilterByPredicate([](const UStaticMeshComponent* Mesh) { return Mesh->GetAttachSocketName() == TEXT("hand_r"); }).Num();
	};
	TestEqual(TEXT("bottle in hand while drinking"), CountBottles(), 1);
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Rig.Hero, WarriorGameplayTags::Shared_Event_HitReact, FGameplayEventData());
	TestFalse(TEXT("weapon back when drinking stops"), Weapon->IsHidden());
	TestEqual(TEXT("bottle gone when drinking stops"), CountBottles(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
