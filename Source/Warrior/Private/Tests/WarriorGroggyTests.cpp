#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Kismet/GameplayStatics.h"
#include "Tests/WarriorTestAbilities.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"

namespace
{
	/** 주인공이 +X를 보고 서 있고 정면 300에 처형 모션이 있는 적이 있다. 공격력과 방어력 0이라 기본 피해가 그대로 들어간다. 적 체력 100. */
	struct FGroggyRig : WarriorTests::FHeroTestRig
	{
		UAbilitySystemComponent* ASC = nullptr;
		AWarriorTestExecutableEnemyCharacter* Enemy = nullptr;
		UAbilitySystemComponent* EnemyASC = nullptr;

		FGroggyRig()
		{
			ASC = Hero->GetAbilitySystemComponent();
			ASC->InitAbilityActorInfo(Hero, Hero);
			ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetAttackPowerAttribute(), 0.f);

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Enemy = World->SpawnActor<AWarriorTestExecutableEnemyCharacter>(FVector(300.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
			EnemyASC = Enemy->GetAbilitySystemComponent();
			EnemyASC->InitAbilityActorInfo(Enemy, Enemy);
			EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetDefensePowerAttribute(), 0.f);
			EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 100.f);
			EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 100.f);
		}

		/** 콤보 1타로 맞힌다. 약공격 1타는 배율이 1이다. */
		void Hit(float BaseDamage, FGameplayTag AttackType) const
		{
			const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UWarriorTestDamageEffect::StaticClass(), 1.f, ASC->MakeEffectContext());
			Spec.Data->SetSetByCallerMagnitude(WarriorGameplayTags::Shared_SetByCaller_BaseDamage, BaseDamage);
			Spec.Data->SetSetByCallerMagnitude(AttackType, 1.f);
			ASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, EnemyASC);
		}

		/** 피해 10짜리 무기를 꺼내 들고 처형 능력을 받는다 */
		void ArmForExecution() const
		{
			AWarriorHeroWeapon* Weapon = CarriedWeapon();
			if (!Weapon)
			{
				Weapon = World->SpawnActor<AWarriorHeroWeapon>();
				Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon);
			}
			Weapon->ItemBaseDamage = 10.f;
			Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
			ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestExecuteAbility::StaticClass()));
		}

		bool IsGroggy() const { return EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Groggy); }
		float EnemyHealth() const { return EnemyASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentHealthAttribute()); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorGroggyLightHitsTest, "DungeonCrawler.Groggy.FiveLightHitsMakeEnemyGroggy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorGroggyLightHitsTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Light);
	}
	TestFalse(TEXT("four hits are not enough"), Rig.IsGroggy());
	Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Light);
	TestTrue(TEXT("fifth hit fills the gauge"), Rig.IsGroggy());
	TestTrue(TEXT("groggy enemy cannot attack"), Rig.EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Staggered));
	TestEqual(TEXT("hits so far dealt normal damage"), Rig.EnemyHealth(), 95.f);

	Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Light);
	TestEqual(TEXT("groggy enemy takes double damage"), Rig.EnemyHealth(), 93.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorGroggyHeavyHitsTest, "DungeonCrawler.Groggy.ThreeHeavyHitsMakeEnemyGroggy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorGroggyHeavyHitsTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy);
	}
	TestFalse(TEXT("two hits are not enough"), Rig.IsGroggy());
	Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy);
	TestTrue(TEXT("third hit fills the gauge"), Rig.IsGroggy());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponGroggyTest, "DungeonCrawler.Groggy.WeaponSetsGroggyPerHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponGroggyTest::RunTest(const FString& Parameters)
{
	// 게이지는 100이다. 기본값(20, 40)이면 약공격 5대, 강공격 3대가 든다.
	{
		const FGroggyRig Rig;
		Rig.ArmForExecution();
		Rig.CarriedWeapon()->HeroWeaponData.LightHitGroggy = 30.f;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Light);
		}
		TestFalse(TEXT("light 30: three hits are 90"), Rig.IsGroggy());
		Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Light);
		TestTrue(TEXT("light 30: fourth hit fills the gauge"), Rig.IsGroggy());
	}
	{
		const FGroggyRig Rig;
		Rig.ArmForExecution();
		Rig.CarriedWeapon()->HeroWeaponData.HeavyHitGroggy = 60.f;
		Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy);
		TestFalse(TEXT("heavy 60: one hit is 60"), Rig.IsGroggy());
		Rig.Hit(1.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy);
		TestTrue(TEXT("heavy 60: second hit fills the gauge"), Rig.IsGroggy());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInvincibleNoDamageTest, "DungeonCrawler.Groggy.InvincibleTargetTakesNoDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInvincibleNoDamageTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	Rig.EnemyASC->AddLooseGameplayTag(WarriorGameplayTags::Shared_Status_Invincible);
	Rig.Hit(30.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Light);
	TestEqual(TEXT("no damage while invincible"), Rig.EnemyHealth(), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExecutionTest, "DungeonCrawler.Groggy.HittingGroggyEnemyExecutesIt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExecutionTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	Rig.ArmForExecution();
	TestFalse(TEXT("not executable before groggy"), Rig.Enemy->CanBeExecuted());
	Rig.Enemy->AddGroggy(100.f);
	TestTrue(TEXT("executable while groggy"), Rig.Enemy->CanBeExecuted());

	Rig.Combat()->OnHitTargetActor(Rig.Enemy);
	TestEqual(TEXT("execution deals weapon damage x4"), Rig.EnemyHealth(), 60.f);
	TestFalse(TEXT("execution ends groggy"), Rig.IsGroggy());
	TestEqual(TEXT("enemy pulled to the pair distance"), FVector::Dist2D(Rig.Hero->GetActorLocation(), Rig.Enemy->GetActorLocation()), 100.0, 1.0);
	TestTrue(TEXT("enemy faces the hero"), FVector::DotProduct(Rig.Enemy->GetActorForwardVector(), Rig.Hero->GetActorForwardVector()) < -0.99);
	TestNull(TEXT("survivor does not use the execution death"), Rig.Enemy->GetExecutionDeathMontage());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorLethalExecutionTest, "DungeonCrawler.Groggy.LethalExecutionUsesExecutionDeath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorLethalExecutionTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	Rig.ArmForExecution();
	Rig.EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 30.f);
	Rig.Enemy->AddGroggy(100.f);

	Rig.Combat()->OnHitTargetActor(Rig.Enemy);
	TestTrue(TEXT("enemy dies"), Rig.EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead));
	TestNotNull(TEXT("death ability gets the execution death"), Rig.Enemy->GetExecutionDeathMontage());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBothHandsExecutionTest, "DungeonCrawler.Groggy.BothHandsExecutionNeedsItsOwnMontages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBothHandsExecutionTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	FWarriorItemInstance Greatsword;
	Greatsword.InstanceId = FGuid::NewGuid();
	Greatsword.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Weapon_Test_BothHands"));
	TestTrue(TEXT("both-hands weapon equipped"), Rig.Equipment()->Equip(Greatsword));
	Rig.ArmForExecution();

	// Rig.Enemy에는 한손용 짝 모션만 있다
	Rig.Enemy->AddGroggy(100.f);
	TestTrue(TEXT("one-hand pair exists"), Rig.Enemy->CanBeExecuted());
	TestFalse(TEXT("no both-hands pair"), Rig.Enemy->CanBeExecuted(true));
	Rig.Combat()->OnHitTargetActor(Rig.Enemy);
	TestTrue(TEXT("not executed: still groggy"), Rig.IsGroggy());
	TestEqual(TEXT("not executed: no execution damage"), Rig.EnemyHealth(), 100.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestBothHandsExecutableEnemyCharacter* Both = Rig.World->SpawnActor<AWarriorTestBothHandsExecutableEnemyCharacter>(FVector(0.f, 300.f, 0.f), FRotator::ZeroRotator, Params);
	UAbilitySystemComponent* BothASC = Both->GetAbilitySystemComponent();
	BothASC->InitAbilityActorInfo(Both, Both);
	BothASC->SetNumericAttributeBase(UWarriorAttributeSet::GetDefensePowerAttribute(), 0.f);
	BothASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 100.f);
	BothASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 30.f);
	Both->AddGroggy(100.f);
	TestTrue(TEXT("both-hands pair exists"), Both->CanBeExecuted(true));
	Rig.Combat()->OnHitTargetActor(Both);
	TestTrue(TEXT("executed and killed"), BothASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead));
	TestNotNull(TEXT("death ability gets the both-hands execution death"), Both->GetExecutionDeathMontage());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorNoPairMotionTest, "DungeonCrawler.Groggy.EnemyWithoutPairMotionIsNotExecuted",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorNoPairMotionTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestEnemyCharacter* Plain = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(FVector(0.f, 300.f, 0.f), FRotator::ZeroRotator, Params);
	Plain->GetAbilitySystemComponent()->InitAbilityActorInfo(Plain, Plain);
	Plain->AddGroggy(100.f);
	TestTrue(TEXT("groggy"), Plain->GetAbilitySystemComponent()->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Groggy));
	TestFalse(TEXT("but not executable"), Plain->CanBeExecuted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorHitStopRestoresTest, "DungeonCrawler.Combat.HitStopRestoresWhenHeroIsGone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorHitStopRestoresTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	TestEqual(TEXT("light"), Rig.Combat()->LightHitStopSeconds, 0.07f);
	TestEqual(TEXT("heavy"), Rig.Combat()->HeavyHitStopSeconds, 0.12f);
	Rig.Combat()->StartHitStop(Rig.Combat()->HeavyHitStopSeconds);
	TestEqual(TEXT("slowed while stopped"), UGameplayStatics::GetGlobalTimeDilation(Rig.World), 0.1f);
	Rig.Hero->Destroy();
	TestEqual(TEXT("restored although the ticker never ran"), UGameplayStatics::GetGlobalTimeDilation(Rig.World), 1.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
