#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemBlueprintLibrary.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Tests/WarriorTestAbilities.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"
#include "WarriorFunctionLibrary.h"

namespace
{
	template <typename EnemyType = AWarriorTestEnemyCharacter>
	AWarriorTestEnemyCharacter* SpawnEnemy(UWorld* World, const FVector& Location)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AWarriorTestEnemyCharacter* Enemy = World->SpawnActor<EnemyType>(Location, FRotator::ZeroRotator, Params);
		Enemy->GetAbilitySystemComponent()->InitAbilityActorInfo(Enemy, Enemy);
		return Enemy;
	}

	/** 주인공이 +X를 보고 서 있고, 정면 200에 적이 있다. 스태미나 100, 마나 0/100. */
	struct FBlockRig : WarriorTests::FHeroTestRig
	{
		UAbilitySystemComponent* ASC = nullptr;
		AWarriorTestEnemyCharacter* Enemy = nullptr;

		FBlockRig()
		{
			ASC = Hero->GetAbilitySystemComponent();
			ASC->InitAbilityActorInfo(Hero, Hero);
			ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxStaminaAttribute(), 100.f);
			ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentStaminaAttribute(), 100.f);
			ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxManaAttribute(), 100.f);
			Enemy = SpawnEnemy(World, FVector(200.f, 0.f, 0.f));
		}

		/** 월드 시각 10초에 막기를 켜고 SecondsLater초 뒤로 시계를 옮긴다 */
		void StartBlock(float SecondsLater) const
		{
			World->TimeSeconds = 10.f;
			ASC->TryActivateAbility(ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestBlockAbility::StaticClass())));
			World->TimeSeconds = 10.f + SecondsLater;
		}

		float Get(const FGameplayAttribute& Attribute) const { return ASC->GetNumericAttribute(Attribute); }

		/** 막는 데 드는 비용이 1.5배인 무기를 꺼내 든다 */
		void DrawWeapon() const
		{
			AWarriorHeroWeapon* Weapon = World->SpawnActor<AWarriorHeroWeapon>();
			Weapon->HeroWeaponData.GuardCostScale = 1.5f;
			Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon);
			Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
		}

		bool EquipTestShield() const
		{
			FWarriorItemInstance Shield;
			Shield.InstanceId = FGuid::NewGuid();
			Shield.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Shield_Test"));
			return Equipment()->Equip(Shield);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockPositionTest, "DungeonCrawler.Block.ValidBlockUsesAttackerPosition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockPositionTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	const auto IsBlockedFrom = [&Rig](float Degrees)
	{
		const float Radians = FMath::DegreesToRadians(Degrees);
		// 공격자도 주인공과 같은 쪽(+X)을 보게 둬서, 바라보는 방향이 아니라 위치로 판정하는지 본다
		AActor* Attacker = SpawnEnemy(Rig.World, FVector(FMath::Cos(Radians), FMath::Sin(Radians), 0.f) * 300.f);
		return UWarriorFunctionLibrary::IsValidBlock(Attacker, Rig.Hero);
	};
	TestTrue(TEXT("weapon: 40 degrees off"), IsBlockedFrom(40.f));
	TestFalse(TEXT("weapon: 50 degrees off"), IsBlockedFrom(50.f));

	TestTrue(TEXT("shield equipped"), Rig.EquipTestShield());
	TestTrue(TEXT("shield: straight ahead"), IsBlockedFrom(0.f));
	TestTrue(TEXT("shield: 50 degrees off"), IsBlockedFrom(50.f));
	TestTrue(TEXT("shield: 50 degrees off on the other side"), IsBlockedFrom(-50.f));
	TestFalse(TEXT("shield: 70 degrees off"), IsBlockedFrom(70.f));
	TestFalse(TEXT("shield: from behind"), IsBlockedFrom(180.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockFacingTest, "DungeonCrawler.Block.BlockingFacesTheCamera",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockFacingTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	const UCharacterMovementComponent* Movement = Rig.Hero->GetCharacterMovement();
	TestTrue(TEXT("walks where it goes"), Movement->bOrientRotationToMovement && !Movement->bUseControllerDesiredRotation);
	Rig.StartBlock(0.f);
	TestTrue(TEXT("blocking: looks where the camera looks"), !Movement->bOrientRotationToMovement && Movement->bUseControllerDesiredRotation);
	const FGameplayTagContainer BlockAbilityTags(WarriorGameplayTags::Player_Ability_Block);
	Rig.ASC->CancelAbilities(&BlockAbilityTags);
	TestTrue(TEXT("lowered: walks where it goes again"), Movement->bOrientRotationToMovement && !Movement->bUseControllerDesiredRotation);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockCostTest, "DungeonCrawler.Block.BlockCostsStamina",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockCostTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	Rig.StartBlock(0.5f);
	TestTrue(TEXT("blocked"), Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f) == EWarriorBlockResult::Blocked);
	TestEqual(TEXT("stamina pays the hit"), Rig.Get(UWarriorAttributeSet::GetCurrentStaminaAttribute()), 70.f);
	TestTrue(TEXT("still blocking"), Rig.ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Blocking));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockRecoilTest, "DungeonCrawler.Block.BlockCutsTheAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockRecoilTest::RunTest(const FString& Parameters)
{
	const auto Block = [this](const FBlockRig& Rig, AWarriorTestEnemyCharacter* Enemy, float StaminaDamage, EWarriorBlockResult Expected)
	{
		UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();
		const FGameplayAbilitySpecHandle Attack = EnemyASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestEnemyMeleeAbility::StaticClass()));
		TestTrue(TEXT("attacking"), EnemyASC->TryActivateAbility(Attack));
		TestTrue(TEXT("block result"), Rig.Hero->ReceiveBlockedAttack(Enemy, StaminaDamage) == Expected);
		const bool bAttacking = EnemyASC->FindAbilitySpecFromHandle(Attack)->IsActive();
		TestEqual(TEXT("held back exactly when the attack was cut"), EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Staggered), !bAttacking);
		return bAttacking;
	};

	const FBlockRig Rig;
	const FVector Ahead(200.f, 0.f, 0.f);
	Rig.StartBlock(0.5f);
	TestFalse(TEXT("a blocked attack is cut"), Block(Rig, SpawnEnemy<AWarriorTestRecoilingEnemyCharacter>(Rig.World, Ahead), 30.f, EWarriorBlockResult::Blocked));
	TestTrue(TEXT("an enemy without a recoil swings through"), Block(Rig, Rig.Enemy, 30.f, EWarriorBlockResult::Blocked));
	TestTrue(TEXT("breaking the guard does not stop the attack"), Block(Rig, SpawnEnemy<AWarriorTestRecoilingEnemyCharacter>(Rig.World, Ahead), 90.f, EWarriorBlockResult::GuardBroken));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponGuardCostTest, "DungeonCrawler.Block.WeaponGuardCostsMore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponGuardCostTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	Rig.DrawWeapon();
	Rig.StartBlock(0.5f);
	TestTrue(TEXT("blocked"), Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f) == EWarriorBlockResult::Blocked);
	TestEqual(TEXT("no shield: the weapon's scale applies"), Rig.Get(UWarriorAttributeSet::GetCurrentStaminaAttribute()), 55.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorShieldGuardCostTest, "DungeonCrawler.Block.ShieldGuardCostUnchanged",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorShieldGuardCostTest::RunTest(const FString& Parameters)
{
	const auto StaminaAfterBlock = [this](bool bDrawWeapon)
	{
		const FBlockRig Rig;
		TestTrue(TEXT("shield equipped"), Rig.EquipTestShield());
		if (bDrawWeapon)
		{
			Rig.DrawWeapon();
		}
		Rig.StartBlock(0.5f);
		Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f);
		return Rig.Get(UWarriorAttributeSet::GetCurrentStaminaAttribute());
	};
	TestEqual(TEXT("with a shield the drawn weapon does not change the cost"), StaminaAfterBlock(true), StaminaAfterBlock(false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponGuardParryTest, "DungeonCrawler.Block.WeaponGuardParries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponGuardParryTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	Rig.DrawWeapon();
	Rig.StartBlock(0.1f);
	TestTrue(TEXT("parried"), Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f) == EWarriorBlockResult::Parried);
	TestEqual(TEXT("parry costs no stamina"), Rig.Get(UWarriorAttributeSet::GetCurrentStaminaAttribute()), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorGuardMontageTest, "DungeonCrawler.Block.GuardMontageComesFromWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorGuardMontageTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	UAnimMontage* ShieldGuard = NewObject<UAnimMontage>();
	UAnimMontage* WeaponGuard = NewObject<UAnimMontage>();
	TestTrue(TEXT("no weapon drawn: fallback"), Rig.Combat()->GetGuardMontageOr(ShieldGuard) == ShieldGuard);
	Rig.DrawWeapon();
	TestTrue(TEXT("weapon without a guard montage: fallback"), Rig.Combat()->GetGuardMontageOr(ShieldGuard) == ShieldGuard);
	Rig.CarriedWeapon()->HeroWeaponData.GuardMontage = WeaponGuard;
	TestTrue(TEXT("weapon's guard montage wins"), Rig.Combat()->GetGuardMontageOr(ShieldGuard) == WeaponGuard);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockParryTest, "DungeonCrawler.Block.EarlyBlockParries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockParryTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	Rig.StartBlock(0.1f);
	TestTrue(TEXT("parried"), Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f) == EWarriorBlockResult::Parried);
	TestEqual(TEXT("parry is free"), Rig.Get(UWarriorAttributeSet::GetCurrentStaminaAttribute()), 100.f);
	TestEqual(TEXT("parry gives mana"), Rig.Get(UWarriorAttributeSet::GetCurrentManaAttribute()), 15.f);
	TestTrue(TEXT("attacker staggered"), Rig.Enemy->GetAbilitySystemComponent()->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Staggered));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockParryGroggyTest, "DungeonCrawler.Block.TwoParriesMakeAttackerGroggy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockParryGroggyTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	const UAbilitySystemComponent* EnemyASC = Rig.Enemy->GetAbilitySystemComponent();
	Rig.StartBlock(0.1f);
	Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f);
	TestFalse(TEXT("one parry is not enough"), EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Groggy));
	Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f);
	TestTrue(TEXT("second parry fills the gauge"), EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Groggy));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockReraisedTest, "DungeonCrawler.Block.ReraisedGuardDoesNotParry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockReraisedTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	UWarriorAbilitySystemComponent* ASC = Rig.Hero->GetWarriorAbilitySystemComponent();
	FGameplayAbilitySpec Spec(UWarriorTestBlockAbility::StaticClass());
	Spec.GetDynamicSpecSourceTags().AddTag(WarriorGameplayTags::InputTag_MustBeHeld_Block);
	const FGameplayAbilitySpecHandle Block = ASC->GiveAbility(Spec);
	Rig.World->TimeSeconds = 10.f;
	ASC->OnAbilityInputPressed(WarriorGameplayTags::InputTag_MustBeHeld_Block);
	TestTrue(TEXT("a fresh press can parry"), Rig.Hero->IsInParryWindow());

	ASC->CancelAbilityHandle(Block);
	Rig.World->TimeSeconds = 10.1f;
	Rig.Hero->Tick(0.01f);
	TestTrue(TEXT("still within the press: can parry"), Rig.Hero->IsInParryWindow());

	ASC->CancelAbilityHandle(Block);
	Rig.World->TimeSeconds = 10.5f;
	Rig.Hero->Tick(0.01f);
	TestTrue(TEXT("the held guard is back up"), ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Blocking));
	TestTrue(TEXT("but it only blocks"), Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f) == EWarriorBlockResult::Blocked);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorHitPushTest, "DungeonCrawler.Combat.HitPushesAndSlows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorHitPushTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	UCharacterMovementComponent* Movement = Rig.Hero->GetCharacterMovement();
	Rig.Hero->RefreshMaxWalkSpeed();
	const float WalkSpeed = Movement->MaxWalkSpeed;
	FGameplayEventData Hit;
	Hit.Instigator = Rig.Enemy;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Rig.Hero, WarriorGameplayTags::Shared_Event_HitReact, Hit);
	const TSharedPtr<FRootMotionSource> Push = Movement->GetRootMotionSource(AWarriorHeroCharacter::HitPushName);
	if (TestTrue(TEXT("pushed"), Push.IsValid()))
	{
		const FVector Offset = static_cast<const FRootMotionSource_ConstantForce&>(*Push).Force * Push->Duration;
		TestTrue(TEXT("20 to 30 cm away from the attacker"), Offset.Equals(FVector(-25.f, 0.f, 0.f), 5.f));
	}
	TestTrue(TEXT("slowed"), Movement->MaxWalkSpeed < WalkSpeed);
	WarriorTests::AdvanceTimers(Rig.World, 0.5f, 0.1f);
	TestEqual(TEXT("back to full speed"), Movement->MaxWalkSpeed, WalkSpeed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockGuardBreakTest, "DungeonCrawler.Block.EmptyStaminaBreaksGuard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockGuardBreakTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	Rig.ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentStaminaAttribute(), 10.f);
	Rig.StartBlock(0.5f);
	TestTrue(TEXT("guard broken"), Rig.Hero->ReceiveBlockedAttack(Rig.Enemy, 30.f) == EWarriorBlockResult::GuardBroken);
	TestEqual(TEXT("stamina empty"), Rig.Get(UWarriorAttributeSet::GetCurrentStaminaAttribute()), 0.f);
	TestTrue(TEXT("guard broken status"), Rig.ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_GuardBroken));
	TestFalse(TEXT("block ability cancelled"), Rig.ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Blocking));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBlockProjectileParryTest, "DungeonCrawler.Block.ProjectileParryStaggersShooter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBlockProjectileParryTest::RunTest(const FString& Parameters)
{
	const FBlockRig Rig;
	AActor* Projectile = Rig.World->SpawnActor<AActor>(FVector(100.f, 0.f, 0.f), FRotator::ZeroRotator);
	Projectile->SetInstigator(Rig.Enemy);
	Rig.StartBlock(0.1f);
	TestTrue(TEXT("parried"), Rig.Hero->ReceiveBlockedAttack(Projectile, 15.f) == EWarriorBlockResult::Parried);
	TestTrue(TEXT("shooter staggered"), Rig.Enemy->GetAbilitySystemComponent()->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Staggered));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
