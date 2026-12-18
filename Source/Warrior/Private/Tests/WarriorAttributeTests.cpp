#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameplayEffect.h"

namespace
{
	/** 빈 액터에 ASC와 속성 세트를 붙인 임시 월드 */
	struct FAttributeTestRig
	{
		UWorld* World = nullptr;
		UWarriorAbilitySystemComponent* ASC = nullptr;

		FAttributeTestRig()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

			AActor* Owner = World->SpawnActor<AActor>();
			ASC = NewObject<UWarriorAbilitySystemComponent>(Owner);
			ASC->RegisterComponent();
			ASC->InitAbilityActorInfo(Owner, Owner);
			ASC->AddSpawnedAttribute(NewObject<UWarriorAttributeSet>(Owner));
		}

		~FAttributeTestRig()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		FActiveGameplayEffectHandle ApplyInfinite(std::initializer_list<TPair<FGameplayAttribute, float>> Modifiers) const
		{
			UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage());
			Effect->DurationPolicy = EGameplayEffectDurationType::Infinite;
			for (const TPair<FGameplayAttribute, float>& Modifier : Modifiers)
			{
				FGameplayModifierInfo& Info = Effect->Modifiers.AddDefaulted_GetRef();
				Info.Attribute = Modifier.Key;
				Info.ModifierOp = EGameplayModOp::AddBase;
				Info.ModifierMagnitude = FScalableFloat(Modifier.Value);
			}
			return ASC->ApplyGameplayEffectToSelf(Effect, 1.f, ASC->MakeEffectContext());
		}

		float Get(const FGameplayAttribute& Attribute) const { return ASC->GetNumericAttribute(Attribute); }
	};
}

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
