#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorDamageMath.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDamageKnownValueTest, "DungeonCrawler.Damage.KnownValue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDamageKnownValueTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("(10 + 5) x 1 x 100 / 200"), WarriorDamageMath::ComputeFinalDamage(10.f, 5.f, 1.f, 100.f), 7.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDamageZeroDefenseFiniteTest, "DungeonCrawler.Damage.ZeroDefenseFinite",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDamageZeroDefenseFiniteTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Zero defense leaves (Base + Atk) x Combo"), WarriorDamageMath::ComputeFinalDamage(10.f, 5.f, 1.2f, 0.f), 18.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDamageHigherDefenseLowerDamageTest, "DungeonCrawler.Damage.HigherDefenseLowerDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDamageHigherDefenseLowerDamageTest::RunTest(const FString& Parameters)
{
	const float LowDefense = WarriorDamageMath::ComputeFinalDamage(10.f, 5.f, 1.f, 10.f);
	const float HighDefense = WarriorDamageMath::ComputeFinalDamage(10.f, 5.f, 1.f, 50.f);
	TestTrue(TEXT("Defense 50 deals less than defense 10"), HighDefense < LowDefense);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDamageNegativeDefenseClampedTest, "DungeonCrawler.Damage.NegativeDefenseClamped",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDamageNegativeDefenseClampedTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Defense -50 counts as 0"), WarriorDamageMath::ComputeFinalDamage(10.f, 5.f, 1.f, -50.f), 15.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
