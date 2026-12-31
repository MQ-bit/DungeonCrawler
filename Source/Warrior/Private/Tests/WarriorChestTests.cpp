#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/Abilities/HeroGameplayAbility_OpenChest.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Dungeon/WarriorTreasureChest.h"
#include "Tests/WarriorTestAbilities.h"
#include "Tests/WarriorTestRig.h"

namespace
{
	/** 앞을 주인공 쪽으로 둔 상자 하나와, 상자를 여는 능력을 가진 주인공 */
	struct FChestTestRig : WarriorTests::FHeroTestRig
	{
		AWarriorTreasureChest* Chest = nullptr;
		UAbilitySystemComponent* ASC = nullptr;
		int32 OpenedCount = 0;

		FChestTestRig()
		{
			ASC = Hero->GetAbilitySystemComponent();
			ASC->InitAbilityActorInfo(Hero, Hero);
			ASC->GiveAbility(FGameplayAbilitySpec(UHeroGameplayAbility_OpenChest::StaticClass()));
			Chest = World->SpawnActor<AWarriorTreasureChest>(Hero->GetActorLocation() + FVector(100.f, 0.f, 0.f), FRotator(0.f, 180.f, 0.f));
			Chest->OnChestOpened.AddLambda([this](const AWarriorTreasureChest&) { ++OpenedCount; });
		}

		void PressOpen() const
		{
			FGameplayEventData Data;
			Data.Target = Chest;
			UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Hero, WarriorGameplayTags::Player_Event_OpenChest, Data);
		}

		bool IsOpening() const { return ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_OpeningChest); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorChestOpensOnceTest, "DungeonCrawler.Chest.OpensOnceAfterTwoDefenselessSeconds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorChestOpensOnceTest::RunTest(const FString& Parameters)
{
	FChestTestRig Rig;
	const auto Give = [&Rig](UClass* Ability) { return Rig.ASC->GiveAbility(FGameplayAbilitySpec(Ability)); };
	const FGameplayAbilitySpecHandle Attack = Give(UWarriorTestLightAttackAbility::StaticClass());
	const FGameplayAbilitySpecHandle Block = Give(UWarriorTestBlockAbility::StaticClass());
	const FGameplayAbilitySpecHandle Roll = Give(UWarriorTestRollAbility::StaticClass());
	const FGameplayAbilitySpecHandle Drink = Give(UWarriorTestDrinkManaAbility::StaticClass());
	Rig.Hero->GetHeroInventoryComponent()->AddPotion(EWarriorPotionType::Mana);

	Rig.PressOpen();
	WarriorTests::AdvanceTimers(Rig.World, 1.75f);
	Rig.Chest->Tick(1.75f);
	TestTrue(TEXT("still opening"), Rig.IsOpening());
	TestTrue(TEXT("progress shown"), FMath::IsNearlyEqual(Rig.Chest->GetOpenProgress(), 0.875f, 0.01f));
	TestEqual(TEXT("not opened early"), Rig.OpenedCount, 0);
	TestFalse(TEXT("no attack"), Rig.ASC->TryActivateAbility(Attack));
	TestFalse(TEXT("no block"), Rig.ASC->TryActivateAbility(Block));
	TestFalse(TEXT("no roll"), Rig.ASC->TryActivateAbility(Roll));
	TestFalse(TEXT("no potion"), Rig.ASC->TryActivateAbility(Drink));

	// 타이머는 첫 틱에 켜져 한 걸음 늦게 센다
	WarriorTests::AdvanceTimers(Rig.World, 0.75f);
	TestEqual(TEXT("opened"), Rig.OpenedCount, 1);
	TestFalse(TEXT("free again"), Rig.IsOpening());
	TestTrue(TEXT("can attack again"), Rig.ASC->TryActivateAbility(Attack));
	Rig.ASC->CancelAbilityHandle(Attack);

	TestNull(TEXT("nothing left to open"), AWarriorTreasureChest::FindNearestOpenable(*Rig.Hero));
	Rig.PressOpen();
	WarriorTests::AdvanceTimers(Rig.World, 2.5f);
	TestEqual(TEXT("opened only once"), Rig.OpenedCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorChestInterruptTest, "DungeonCrawler.Chest.HitOrMoveStopsOpening",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorChestInterruptTest::RunTest(const FString& Parameters)
{
	FChestTestRig Rig;
	Rig.PressOpen();
	WarriorTests::AdvanceTimers(Rig.World, 1.f);
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Rig.Hero, WarriorGameplayTags::Shared_Event_HitReact, FGameplayEventData());
	TestFalse(TEXT("hit stops opening"), Rig.IsOpening());

	Rig.PressOpen();
	TestTrue(TEXT("opens again from the start"), Rig.IsOpening());
	WarriorTests::AdvanceTimers(Rig.World, 1.f);
	Rig.Hero->SetActorLocation(Rig.Hero->GetActorLocation() - FVector(40.f, 0.f, 0.f));
	WarriorTests::AdvanceTimers(Rig.World, 0.25f);
	TestFalse(TEXT("moving stops opening"), Rig.IsOpening());

	WarriorTests::AdvanceTimers(Rig.World, 2.f);
	TestEqual(TEXT("never opened"), Rig.OpenedCount, 0);
	TestTrue(TEXT("still openable"), AWarriorTreasureChest::FindNearestOpenable(*Rig.Hero) == Rig.Chest);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorChestReachTest, "DungeonCrawler.Chest.OpensOnlyFromTheFrontInReach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorChestReachTest::RunTest(const FString& Parameters)
{
	const FChestTestRig Rig;
	const FVector ChestAt = Rig.Chest->GetActorLocation();
	const auto CanOpenFrom = [&](const FVector& Offset)
	{
		Rig.Hero->SetActorLocation(ChestAt + Offset);
		return Rig.Chest->CanBeOpenedBy(*Rig.Hero);
	};
	TestTrue(TEXT("front"), CanOpenFrom(FVector(-100.f, 0.f, 0.f)));
	TestFalse(TEXT("behind"), CanOpenFrom(FVector(100.f, 0.f, 0.f)));
	TestFalse(TEXT("too far"), CanOpenFrom(FVector(-250.f, 0.f, 0.f)));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
