#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/WarriorTestRig.h"
#include "WarriorGameplayTags.h"

namespace
{
	float MaxWalkSpeedOf(const WarriorTests::FHeroTestRig& Rig) { return Rig.Hero->GetCharacterMovement()->MaxWalkSpeed; }

	void SetHeroBase(const WarriorTests::FHeroTestRig& Rig, const FGameplayAttribute& Attribute, float Value)
	{
		Rig.Hero->GetWarriorAbilitySystemComponent()->SetNumericAttributeBase(Attribute, Value);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorMovementSpeedScalesWalkTest, "DungeonCrawler.Speed.MovementSpeedScalesWalkSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorMovementSpeedScalesWalkTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;

	SetHeroBase(Rig, UWarriorAttributeSet::GetMovementSpeedAttribute(), 1.2f);

	TestEqual(TEXT("400 x 1.2"), MaxWalkSpeedOf(Rig), 480.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWalkBaseKeepsSpeedTest, "DungeonCrawler.Speed.TargetLockBaseKeepsEquipmentSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWalkBaseKeepsSpeedTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	SetHeroBase(Rig, UWarriorAttributeSet::GetMovementSpeedAttribute(), 1.2f);

	Rig.Hero->SetWalkSpeedBase(150.f);
	TestEqual(TEXT("Locked with legs: 150 x 1.2"), MaxWalkSpeedOf(Rig), 180.f, KINDA_SMALL_NUMBER);

	SetHeroBase(Rig, UWarriorAttributeSet::GetMovementSpeedAttribute(), 1.f);
	TestEqual(TEXT("Legs removed while locked"), MaxWalkSpeedOf(Rig), 150.f, KINDA_SMALL_NUMBER);

	Rig.Hero->ResetWalkSpeedBase();
	TestEqual(TEXT("Lock released: back to the default, not a cached value"), MaxWalkSpeedOf(Rig), 400.f, KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorAttackSpeedRateTest, "DungeonCrawler.Speed.AttackSpeedScalesAttackMontages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorAttackSpeedRateTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	const UWarriorAbilitySystemComponent* ASC = Rig.Hero->GetWarriorAbilitySystemComponent();
	SetHeroBase(Rig, UWarriorAttributeSet::GetAttackSpeedAttribute(), 1.5f);

	TestEqual(TEXT("Light attack"), ASC->GetAttackMontagePlayRate(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Attack_Light_Axe), 1.f), 1.5f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Weapon special keeps its own rate"), ASC->GetAttackMontagePlayRate(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_SpecialWeaponAbility_Heavy), 2.f), 3.f, KINDA_SMALL_NUMBER);
	TestEqual(TEXT("Roll is not an attack"), ASC->GetAttackMontagePlayRate(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Roll), 1.f), 1.f, KINDA_SMALL_NUMBER);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
