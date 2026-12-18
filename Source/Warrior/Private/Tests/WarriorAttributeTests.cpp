#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"

using FAttributeTestRig = WarriorTests::FAbilityTestRig;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorAttributeDefaultSpeedsTest, "DungeonCrawler.Attributes.DefaultSpeedsAreOne",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorAttributeDefaultSpeedsTest::RunTest(const FString& Parameters)
{
	const UWarriorAttributeSet* Set = NewObject<UWarriorAttributeSet>();
	TestEqual(TEXT("MovementSpeed"), Set->GetMovementSpeed(), 1.f);
	TestEqual(TEXT("AttackSpeed"), Set->GetAttackSpeed(), 1.f);
	TestEqual(TEXT("CurrentMana"), Set->GetCurrentMana(), 0.f);
	TestEqual(TEXT("MaxMana"), Set->GetMaxMana(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorAttributeSpeedAndDefenseClampedTest, "DungeonCrawler.Attributes.SpeedAndDefenseClamped",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorAttributeSpeedAndDefenseClampedTest::RunTest(const FString& Parameters)
{
	const FAttributeTestRig Rig;

	const FActiveGameplayEffectHandle High = Rig.ApplyInfinite({
		{UWarriorAttributeSet::GetMovementSpeedAttribute(), 5.f},
		{UWarriorAttributeSet::GetAttackSpeedAttribute(), 5.f},
		{UWarriorAttributeSet::GetDefensePowerAttribute(), -100.f}
	});
	TestEqual(TEXT("MovementSpeed upper bound"), Rig.Get(UWarriorAttributeSet::GetMovementSpeedAttribute()), 1.5f);
	TestEqual(TEXT("AttackSpeed upper bound"), Rig.Get(UWarriorAttributeSet::GetAttackSpeedAttribute()), 2.f);
	TestEqual(TEXT("DefensePower floor"), Rig.Get(UWarriorAttributeSet::GetDefensePowerAttribute()), 0.f);
	Rig.ASC->RemoveActiveGameplayEffect(High);

	Rig.ApplyInfinite({
		{UWarriorAttributeSet::GetMovementSpeedAttribute(), -5.f},
		{UWarriorAttributeSet::GetAttackSpeedAttribute(), -5.f}
	});
	TestEqual(TEXT("MovementSpeed lower bound"), Rig.Get(UWarriorAttributeSet::GetMovementSpeedAttribute()), 0.5f);
	TestEqual(TEXT("AttackSpeed lower bound"), Rig.Get(UWarriorAttributeSet::GetAttackSpeedAttribute()), 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorAttributeMaxHealthDropTest, "DungeonCrawler.Attributes.MaxHealthDropLowersCurrentHealth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorAttributeMaxHealthDropTest::RunTest(const FString& Parameters)
{
	const FAttributeTestRig Rig;
	Rig.ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 100.f);
	Rig.ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 80.f);

	const FActiveGameplayEffectHandle Handle = Rig.ApplyInfinite({{UWarriorAttributeSet::GetMaxHealthAttribute(), -50.f}});
	TestEqual(TEXT("CurrentHealth follows the lower max"), Rig.Get(UWarriorAttributeSet::GetCurrentHealthAttribute()), 50.f);

	Rig.ASC->RemoveActiveGameplayEffect(Handle);
	TestEqual(TEXT("MaxHealth restored"), Rig.Get(UWarriorAttributeSet::GetMaxHealthAttribute()), 100.f);
	TestEqual(TEXT("CurrentHealth stays when max rises"), Rig.Get(UWarriorAttributeSet::GetCurrentHealthAttribute()), 50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorAttributeMaxHealthFloorTest, "DungeonCrawler.Attributes.MaxHealthDropKeepsOneHealth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorAttributeMaxHealthFloorTest::RunTest(const FString& Parameters)
{
	const FAttributeTestRig Rig;
	Rig.ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 100.f);
	Rig.ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 100.f);

	Rig.ApplyInfinite({{UWarriorAttributeSet::GetMaxHealthAttribute(), -100.f}});
	TestEqual(TEXT("Unequipping never kills"), Rig.Get(UWarriorAttributeSet::GetCurrentHealthAttribute()), 1.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
