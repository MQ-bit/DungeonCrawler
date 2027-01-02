#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/CollisionProfile.h"
#include "Engine/StaticMeshActor.h"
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

		/** 약공격 1타는 배율이 1이다. */
		void Hit(float BaseDamage, FGameplayTag AttackType, int32 ComboCount = 1, const UGameplayAbility* Ability = nullptr) const
		{
			FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
			Context.SetAbility(Ability);
			const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UWarriorTestDamageEffect::StaticClass(), 1.f, Context);
			Spec.Data->SetSetByCallerMagnitude(WarriorGameplayTags::Shared_SetByCaller_BaseDamage, BaseDamage);
			Spec.Data->SetSetByCallerMagnitude(AttackType, ComboCount);
			ASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, EnemyASC);
		}

		/** 피해 10짜리 무기를 꺼내 들고 처형 능력을 받는다. 처형은 Motions이고 세우는 거리는 100, 140, 180...이다. */
		void ArmForExecution(const TArray<FName>& Motions = { TEXT("Test_A") }) const
		{
			AWarriorHeroWeapon* Weapon = CarriedWeapon();
			if (!Weapon)
			{
				Weapon = World->SpawnActor<AWarriorHeroWeapon>();
				Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon);
			}
			Weapon->ItemBaseDamage = 10.f;
			for (const FName& Motion : Motions)
			{
				FWarriorExecution& Execution = Weapon->HeroWeaponData.Executions.AddDefaulted_GetRef();
				Execution.Motion = Motion;
				Execution.PairDistance = 60.f + 40.f * Weapon->HeroWeaponData.Executions.Num();
			}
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorHeavyAttackDamageTest, "DungeonCrawler.Damage.HeavyAttackHitsHarderThanSkills",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorHeavyAttackDamageTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	const UGameplayAbility* HeavyAttack = GetDefault<UWarriorTestHeavyAttackAbility>();
	Rig.Hit(10.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy, 1, HeavyAttack);
	TestEqual(TEXT("first heavy attack is x1.6"), Rig.EnemyHealth(), 84.f, KINDA_SMALL_NUMBER * 10.f);
	Rig.Hit(10.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy, 2, HeavyAttack);
	TestEqual(TEXT("second heavy attack is x1.75"), Rig.EnemyHealth(), 66.5f, KINDA_SMALL_NUMBER * 10.f);

	const FGroggyRig SkillRig;
	SkillRig.Hit(10.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy);
	TestEqual(TEXT("shield charge and weapon skills stay at x1.15"), SkillRig.EnemyHealth(), 88.5f, KINDA_SMALL_NUMBER * 10.f);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWarCryDamageTest, "DungeonCrawler.Damage.WarCryHelpsWithoutAttackPower",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWarCryDamageTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	Rig.ASC->AddLooseGameplayTag(WarriorGameplayTags::Player_Status_WarCry);
	Rig.Hit(30.f, WarriorGameplayTags::Player_SetByCaller_AttackType_Light);
	TestEqual(TEXT("30 damage becomes 36"), Rig.EnemyHealth(), 64.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExecutionTest, "DungeonCrawler.Groggy.HittingGroggyEnemyExecutesIt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExecutionTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	Rig.ArmForExecution();
	TestFalse(TEXT("not executable before groggy"), Rig.Enemy->CanBeExecuted(TEXT("Test_A")));
	Rig.Enemy->AddGroggy(100.f);
	TestTrue(TEXT("executable while groggy"), Rig.Enemy->CanBeExecuted(TEXT("Test_A")));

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExecutionVarietyTest, "DungeonCrawler.Groggy.ExecutionsVaryWithoutRepeating",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExecutionVarietyTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	// 적에게 Test_C의 짝 모션은 없다
	Rig.ArmForExecution({ TEXT("Test_A"), TEXT("Test_B"), TEXT("Test_C") });
	Rig.EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 1000.f);
	Rig.EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 1000.f);

	double LastDistance = 0.0;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		Rig.Enemy->AddGroggy(100.f);
		Rig.Combat()->OnHitTargetActor(Rig.Enemy);
		Rig.Combat()->ToggleWeaponCollision(false);
		TestFalse(TEXT("executed"), Rig.IsGroggy());
		const double Distance = FVector::Dist2D(Rig.Hero->GetActorLocation(), Rig.Enemy->GetActorLocation());
		TestTrue(TEXT("only motions the enemy can answer"), FMath::IsNearlyEqual(Distance, 100.0, 1.0) || FMath::IsNearlyEqual(Distance, 140.0, 1.0));
		TestFalse(TEXT("never the same motion twice in a row"), FMath::IsNearlyEqual(Distance, LastDistance, 1.0));
		LastDistance = Distance;
	}
	TestEqual(TEXT("every execution dealt damage"), Rig.EnemyHealth(), 1000.f - 8 * 40.f);
	TestFalse(TEXT("capsules collide again afterwards"), Cast<UPrimitiveComponent>(Rig.Hero->GetRootComponent())->GetMoveIgnoreActors().Contains(Rig.Enemy));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExecutionAgainstWallTest, "DungeonCrawler.Groggy.ExecutionKeepsItsDistanceAgainstWall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExecutionAgainstWallTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	Rig.ArmForExecution({ TEXT("Test_C"), TEXT("Test_B") });
	Rig.Enemy->SetActorLocation(FVector(120.f, 0.f, 0.f));
	AStaticMeshActor* Wall = Rig.World->SpawnActor<AStaticMeshActor>(FVector(171.f + Rig.Enemy->GetSimpleCollisionRadius(), 0.f, 0.f), FRotator::ZeroRotator);
	Wall->SetMobility(EComponentMobility::Movable);
	Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Wall->GetStaticMeshComponent()->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

	Rig.Enemy->AddGroggy(100.f);
	Rig.Combat()->OnHitTargetActor(Rig.Enemy);
	TestFalse(TEXT("executed"), Rig.IsGroggy());
	TestTrue(TEXT("enemy stays in front of the wall"), Rig.Enemy->GetActorLocation().X < 122.0);
	TestEqual(TEXT("hero steps back instead"), FVector::Dist2D(Rig.Hero->GetActorLocation(), Rig.Enemy->GetActorLocation()), 140.0, 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorNoMatchingExecutionTest, "DungeonCrawler.Groggy.WeaponWithoutMatchingExecutionHitsNormally",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorNoMatchingExecutionTest::RunTest(const FString& Parameters)
{
	const FGroggyRig Rig;
	Rig.ArmForExecution({ TEXT("Test_C") });
	Rig.Enemy->AddGroggy(100.f);
	Rig.Combat()->OnHitTargetActor(Rig.Enemy);
	TestTrue(TEXT("not executed: still groggy"), Rig.IsGroggy());
	TestEqual(TEXT("not executed: no execution damage"), Rig.EnemyHealth(), 100.f);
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
	TestFalse(TEXT("but not executable"), Plain->CanBeExecuted(TEXT("Test_A")));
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
