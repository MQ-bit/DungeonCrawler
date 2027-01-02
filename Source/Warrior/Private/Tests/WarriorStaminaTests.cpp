#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorStaminaMath.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/Stamina/HeroStaminaComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Items/WarriorItemDefinition.h"
#include "Tests/WarriorTestRig.h"

namespace
{
	struct FStaminaRig : WarriorTests::FHeroTestRig
	{
		UAbilitySystemComponent* ASC() const { return Hero->GetAbilitySystemComponent(); }
		UHeroStaminaComponent* Stamina() const { return Hero->GetHeroStaminaComponent(); }
		float Get() const { return ASC()->GetNumericAttribute(UWarriorAttributeSet::GetCurrentStaminaAttribute()); }
		void Set(float Value) const { ASC()->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentStaminaAttribute(), Value); }
		void Tick(float Seconds) const { Stamina()->TickComponent(Seconds, LEVELTICK_All, nullptr); }

		FStaminaRig()
		{
			ASC()->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxStaminaAttribute(), 100.f);
			Set(100.f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStaminaStepTest, "DungeonCrawler.Stamina.Step",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStaminaStepTest::RunTest(const FString& Parameters)
{
	using WarriorStaminaMath::Step;
	TestEqual(TEXT("no regen before the delay"), Step(50.f, 100.f, 0.5f, 0.5f, false, false, 1.f, 15.f), 50.f);
	TestEqual(TEXT("30 per second after the delay"), Step(50.f, 100.f, 1.f, 1.f, false, false, 1.f, 15.f), 80.f);
	TestEqual(TEXT("10 per second while blocking"), Step(50.f, 100.f, 1.f, 1.f, false, true, 1.f, 15.f), 60.f);
	TestEqual(TEXT("regen scale multiplies"), Step(50.f, 100.f, 1.f, 1.f, false, false, 1.5f, 15.f), 95.f);
	TestEqual(TEXT("sprint drains 15 per second"), Step(50.f, 100.f, 1.f, 5.f, true, false, 1.f, 15.f), 35.f);
	TestEqual(TEXT("floor at zero"), Step(5.f, 100.f, 1.f, 5.f, true, false, 1.f, 15.f), 0.f);
	TestEqual(TEXT("cap at max"), Step(95.f, 100.f, 1.f, 5.f, false, false, 1.f, 15.f), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStaminaRegenDelayTest, "DungeonCrawler.Stamina.RegenWaitsAfterSpending",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStaminaRegenDelayTest::RunTest(const FString& Parameters)
{
	const FStaminaRig Rig;
	Rig.Set(60.f);
	Rig.Tick(0.5f);
	TestEqual(TEXT("no regen within the delay"), Rig.Get(), 60.f);
	Rig.Tick(1.f);
	TestTrue(TEXT("regenerates after the delay"), Rig.Get() > 60.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStaminaSprintLockTest, "DungeonCrawler.Stamina.SprintLocksUntilThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStaminaSprintLockTest::RunTest(const FString& Parameters)
{
	const FStaminaRig Rig;
	Rig.Hero->GetCharacterMovement()->Velocity = FVector(300.f, 0.f, 0.f);
	Rig.Set(10.f);
	Rig.Stamina()->SetSprintHeld(true);
	TestTrue(TEXT("sprints while held and moving"), Rig.Stamina()->IsSprinting());
	Rig.Tick(0.1f);
	TestEqual(TEXT("sprinting raises walk speed"), Rig.Hero->GetCharacterMovement()->MaxWalkSpeed, 400.f * WarriorStaminaMath::SprintSpeedScale);

	Rig.Tick(1.f);
	TestEqual(TEXT("drained to zero"), Rig.Get(), 0.f);
	TestFalse(TEXT("empty stops sprinting"), Rig.Stamina()->IsSprinting());
	TestEqual(TEXT("walk speed back to normal"), Rig.Hero->GetCharacterMovement()->MaxWalkSpeed, 400.f);

	Rig.Set(15.f);
	TestFalse(TEXT("still locked below the threshold"), Rig.Stamina()->IsSprinting());
	Rig.Set(WarriorStaminaMath::SprintRestartThreshold);
	TestTrue(TEXT("unlocked at the threshold"), Rig.Stamina()->IsSprinting());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStaminaLockedSprintTest, "DungeonCrawler.Stamina.SprintKeepsFullSpeedWhileLocked",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStaminaLockedSprintTest::RunTest(const FString& Parameters)
{
	const FStaminaRig Rig;
	const UCharacterMovementComponent* Movement = Rig.Hero->GetCharacterMovement();
	Rig.Hero->SetWalkSpeedBase(300.f);
	Rig.Hero->GetCharacterMovement()->Velocity = FVector(300.f, 0.f, 0.f);
	Rig.Stamina()->SetSprintHeld(true);
	Rig.Tick(0.1f);
	TestEqual(TEXT("sprinting while locked"), Movement->MaxWalkSpeed, 400.f * WarriorStaminaMath::SprintSpeedScale);
	TestTrue(TEXT("the animation sees it"), Rig.Stamina()->WasSprinting());

	Rig.Stamina()->SetSprintHeld(false);
	Rig.Tick(0.1f);
	TestEqual(TEXT("walking while locked"), Movement->MaxWalkSpeed, 300.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStaminaLoadTest, "DungeonCrawler.Stamina.LoadSlowsAndTires",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStaminaLoadTest::RunTest(const FString& Parameters)
{
	const FStaminaRig Rig;
	const auto PickUpGreatsword = [&Rig]()
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Greatsword"));
		return Rig.Hero->GetHeroInventoryComponent()->AddToBag(Item);
	};
	const UCharacterMovementComponent* Movement = Rig.Hero->GetCharacterMovement();

	TestTrue(TEXT("first greatsword fits"), PickUpGreatsword());
	Rig.Tick(0.1f);
	TestEqual(TEXT("medium walks at 95%"), Movement->MaxWalkSpeed, 380.f, KINDA_SMALL_NUMBER);

	TestTrue(TEXT("second greatsword fits"), PickUpGreatsword());
	Rig.Tick(0.1f);
	TestEqual(TEXT("heavy walks at 85%"), Movement->MaxWalkSpeed, 340.f, KINDA_SMALL_NUMBER);

	Rig.Hero->GetCharacterMovement()->Velocity = FVector(300.f, 0.f, 0.f);
	Rig.Stamina()->SetSprintHeld(true);
	Rig.Tick(1.f);
	TestEqual(TEXT("heavy sprint drains 20 per second"), Rig.Get(), 80.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("heavy sprint speed"), Movement->MaxWalkSpeed, 510.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStaminaMaxDropTest, "DungeonCrawler.Stamina.MaxDropLowersCurrent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStaminaMaxDropTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FAbilityTestRig Rig;
	Rig.SetBase(UWarriorAttributeSet::GetMaxStaminaAttribute(), 100.f);
	Rig.SetBase(UWarriorAttributeSet::GetCurrentStaminaAttribute(), 100.f);
	Rig.SetBase(UWarriorAttributeSet::GetMaxManaAttribute(), 100.f);
	Rig.SetBase(UWarriorAttributeSet::GetCurrentManaAttribute(), 100.f);

	Rig.ApplyInfinite({{UWarriorAttributeSet::GetMaxStaminaAttribute(), -40.f}, {UWarriorAttributeSet::GetMaxManaAttribute(), -40.f}});
	TestEqual(TEXT("CurrentStamina follows the lower max"), Rig.Get(UWarriorAttributeSet::GetCurrentStaminaAttribute()), 60.f);
	TestEqual(TEXT("CurrentMana follows the lower max"), Rig.Get(UWarriorAttributeSet::GetCurrentManaAttribute()), 60.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStaminaNoSprintWhileRollingTest, "DungeonCrawler.Stamina.NoSprintWhileRollingOrCharging",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStaminaNoSprintWhileRollingTest::RunTest(const FString& Parameters)
{
	const FStaminaRig Rig;
	Rig.Hero->GetCharacterMovement()->Velocity = FVector(600.f, 0.f, 0.f);
	Rig.Stamina()->SetSprintHeld(true);
	for (const FGameplayTag& Tag : { WarriorGameplayTags::Player_Status_Rolling.GetTag(), WarriorGameplayTags::Player_Status_Charging.GetTag() })
	{
		Rig.ASC()->AddLooseGameplayTag(Tag);
		TestFalse(*FString::Printf(TEXT("no sprint while %s"), *Tag.ToString()), Rig.Stamina()->IsSprinting());
		Rig.ASC()->RemoveLooseGameplayTag(Tag);
	}
	TestTrue(TEXT("sprints again after"), Rig.Stamina()->IsSprinting());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
