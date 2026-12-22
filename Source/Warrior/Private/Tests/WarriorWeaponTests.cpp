#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimInstance.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Items/WarriorItemDefinition.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"
#include "WarriorGameplayTags.h"

namespace
{
	using WarriorTests::FHeroTestRig;

	// Content/Items/Definitions의 테스트용 무기: 네이티브 AWarriorHeroWeapon을 쓰고 데미지는 20과 30
	const TCHAR* TestWeaponName = TEXT("DA_Item_Weapon_Test");
	const TCHAR* TestHeavyWeaponName = TEXT("DA_Item_Weapon_Test_Heavy");

	FWarriorItemInstance MakeWeaponItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}

	const TCHAR* AxeClassPath = TEXT("/Game/PlayerCharacter/HeroWeapon/BP_HeroAxe_Starter.BP_HeroAxe_Starter_C");
	const TCHAR* SwordClassPath = TEXT("/Game/PlayerCharacter/HeroWeapon/BP_HeroSword.BP_HeroSword_C");

	/** 실제 무기 블루프린트를 손에 들고 몽타주를 재생할 수 있는 주인공. 월드를 틱하지 않으므로 몽타주는 첫 프레임에 머문다. */
	struct FDrawnWeaponRig : FHeroTestRig
	{
		UAbilitySystemComponent* ASC = nullptr;
		AWarriorHeroWeapon* Weapon = nullptr;

		explicit FDrawnWeaponRig(const TCHAR* WeaponClassPath)
		{
			Hero->GetMesh()->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Assets/HeroCharacter/SK_CharM_Barbarous.SK_CharM_Barbarous")));
			Hero->GetMesh()->SetAnimInstanceClass(UAnimInstance::StaticClass());
			ASC = Hero->GetAbilitySystemComponent();
			ASC->InitAbilityActorInfo(Hero, Hero);

			Weapon = World->SpawnActor<AWarriorHeroWeapon>(LoadClass<AWarriorHeroWeapon>(nullptr, WeaponClassPath));
			Weapon->ItemBaseDamage = 10.f;
			Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon, true);
			Hero->AttachWeaponToHand(Weapon);
		}

		FGameplayAbilitySpecHandle Give(const TCHAR* AbilityClassPath) const
		{
			return ASC->GiveAbility(FGameplayAbilitySpec(LoadClass<UGameplayAbility>(nullptr, AbilityClassPath)));
		}

		/** 능력을 주고 켠다. 켜지지 않으면 빈 핸들 */
		FGameplayAbilitySpecHandle Activate(const TCHAR* AbilityClassPath) const
		{
			const FGameplayAbilitySpecHandle Handle = Give(AbilityClassPath);
			return ASC->TryActivateAbility(Handle) && IsActive(Handle) ? Handle : FGameplayAbilitySpecHandle();
		}

		bool IsActive(FGameplayAbilitySpecHandle Handle) const
		{
			const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromHandle(Handle);
			return Spec && Spec->IsActive();
		}

		/** 무기가 이 적에게 닿았을 때 전투 컴포넌트가 보내는 것과 같은 이벤트 */
		void SendMeleeHit(AActor* Target) const
		{
			FGameplayEventData Data;
			Data.Instigator = Hero;
			Data.Target = Target;
			ASC->HandleGameplayEvent(WarriorGameplayTags::Shared_Event_MeleeHit, &Data);
		}

		AWarriorTestEnemyCharacter* SpawnTarget(const FVector& Location) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AWarriorTestEnemyCharacter* Enemy = World->SpawnActor<AWarriorTestEnemyCharacter>(Location, FRotator::ZeroRotator, Params);
			UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();
			EnemyASC->InitAbilityActorInfo(Enemy, Enemy);
			EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 100.f);
			EnemyASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 100.f);
			return Enemy;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSpawnsHolsteredTest, "DungeonCrawler.Weapon.WeaponItemSpawnsHolsteredWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSpawnsHolsteredTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;

	TestTrue(TEXT("Equip weapon item"), Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName)));

	const AWarriorHeroWeapon* Weapon = Rig.CarriedWeapon();
	if (!TestNotNull(TEXT("Weapon registered as carried"), Weapon))
	{
		return true;
	}
	TestEqual(TEXT("ItemBaseDamage from the definition"), Weapon->ItemBaseDamage, 20.f);
	TestTrue(TEXT("Owned by the hero"), Weapon->GetOwner() == Rig.Hero && Weapon->GetInstigator() == Rig.Hero);
	TestTrue(TEXT("Attached to the hero"), Weapon->GetAttachParentActor() == Rig.Hero);
	TestFalse(TEXT("Holstered, not drawn"), Rig.Combat()->CurrentEquippedWeaponTag.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponDamageFromItemTest, "DungeonCrawler.Weapon.WeaponDamageComesFromItem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponDamageFromItemTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));
	if (!TestNotNull(TEXT("Weapon carried"), Rig.CarriedWeapon()))
	{
		return true;
	}
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;

	TestEqual(TEXT("Damage at any level is the item's"), Rig.Combat()->GetHeroCurrentEquippWeaponDamageAtLevel(3.f), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwapHolsteredTest, "DungeonCrawler.Weapon.SwapWhileHolsteredReplacesActor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwapHolsteredTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));
	const AWarriorHeroWeapon* OldWeapon = Rig.CarriedWeapon();

	TestTrue(TEXT("Swap to the heavy weapon"), Rig.Equipment()->Equip(MakeWeaponItem(TestHeavyWeaponName)));

	const AWarriorHeroWeapon* NewWeapon = Rig.CarriedWeapon();
	if (!TestNotNull(TEXT("New weapon carried"), NewWeapon))
	{
		return true;
	}
	TestTrue(TEXT("A new actor"), NewWeapon != OldWeapon);
	TestFalse(TEXT("Old actor destroyed"), IsValid(OldWeapon));
	TestEqual(TEXT("One weapon actor in the world"), Rig.WeaponActorCount(), 1);
	TestEqual(TEXT("Heavy damage"), NewWeapon->ItemBaseDamage, 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwapDrawnTest, "DungeonCrawler.Weapon.SwapRejectedWhenDrawnWeaponCannotBeStowed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwapDrawnTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));
	const AWarriorHeroWeapon* DrawnWeapon = Rig.CarriedWeapon();
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;

	// 이 주인공에게는 무기를 넣는 능력이 없다
	TestFalse(TEXT("Swap rejected"), Rig.Equipment()->Equip(MakeWeaponItem(TestHeavyWeaponName)));
	TestTrue(TEXT("Still the same weapon"), Rig.CarriedWeapon() == DrawnWeapon);
	TestEqual(TEXT("Still one weapon actor"), Rig.WeaponActorCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSlotKeptTest, "DungeonCrawler.Weapon.WeaponSlotCannotBeEmptied",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSlotKeptTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AddExpectedMessage(TEXT("Unequip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName));

	TestFalse(TEXT("Weapon slot stays filled"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Weapon));
	TestNotNull(TEXT("Weapon still carried"), Rig.CarriedWeapon());
	TestNotNull(TEXT("Weapon item still equipped"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Weapon));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponUnregisterTest, "DungeonCrawler.Weapon.UnregisterClearsCurrentWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponUnregisterTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Rig.Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon, true);

	Rig.Combat()->UnregisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe);

	TestNull(TEXT("Removed from the carried map"), Rig.Combat()->GetCharacterCarriedWeaponByTag(WarriorGameplayTags::Player_Weapon_Axe));
	TestFalse(TEXT("Current weapon tag cleared"), Rig.Combat()->CurrentEquippedWeaponTag.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponHolsterOffsetTest, "DungeonCrawler.Weapon.HolsterUsesSocketAndOffset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponHolsterOffsetTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("pelvis");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));

	// 손에 쥔 상태(다른 소켓, 오프셋 없음)에서 넣어도 넣는 자리로 돌아가야 한다
	Weapon->AttachToComponent(Rig.Hero->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("AxeRightHandSocket"));
	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	TestEqual(TEXT("holster socket"), Weapon->GetRootComponent()->GetAttachSocketName(), FName(TEXT("pelvis")));
	TestTrue(TEXT("holster offset location"), Weapon->GetRootComponent()->GetRelativeLocation().Equals(FVector(11.f, 15.f, -15.f), 0.01f));
	TestTrue(TEXT("holster offset rotation"), Weapon->GetRootComponent()->GetRelativeRotation().Equals(FRotator(10.f, 20.f, 30.f), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponScabbardStaysTest, "DungeonCrawler.Weapon.ScabbardStaysAtHolster",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponScabbardStaysTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("pelvis");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));
	UStaticMeshComponent* Scabbard = Weapon->GetScabbardMesh();
	Scabbard->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Scabbard->SetRelativeLocation(FVector(0.f, 0.f, 30.f));

	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	const FVector SheathedLocation = Scabbard->GetComponentLocation();

	// 칼을 손으로 옮겨도 칼집은 넣어 둔 자리에 남아야 한다
	Weapon->AttachToComponent(Rig.Hero->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("AxeRightHandSocket"));
	TestTrue(TEXT("scabbard parent is the body"), Scabbard->GetAttachParent() == Rig.Hero->GetMesh());
	TestEqual(TEXT("scabbard socket"), Scabbard->GetAttachSocketName(), FName(TEXT("pelvis")));
	TestTrue(TEXT("scabbard did not move"), Scabbard->GetComponentLocation().Equals(SheathedLocation, 0.01f));

	// 다시 넣어도 칼집 자리는 그대로다
	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	TestTrue(TEXT("scabbard unchanged after re-holster"), Scabbard->GetComponentLocation().Equals(SheathedLocation, 0.01f));

	// 칼집 메시가 없는 무기(도끼)는 칼집이 무기를 따라다닌다
	AWarriorHeroWeapon* Axe = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Axe->AttachToHolster(Rig.Hero->GetMesh());
	TestTrue(TEXT("empty scabbard stays on the weapon"), Axe->GetScabbardMesh()->GetAttachParent() == Axe->GetRootComponent());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponDrawnOnVisibleHandTest, "DungeonCrawler.Weapon.DrawnWeaponFollowsVisibleHand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponDrawnOnVisibleHandTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	// 강의 메시는 숨어 있으므로 꺼낸 무기는 보이는 Dark Knight 손뼈를 따라야 주먹과 맞는다
	Rig.Hero->AttachWeaponToHand(Weapon);

	const FWarriorVisibleAttachPoint& Hand = Rig.Hero->VisibleAttachPoints.FindChecked(TEXT("AxeRightHandSocket"));
	TestTrue(TEXT("parent is the visible leader mesh"), Weapon->GetRootComponent()->GetAttachParent() == Rig.Hero->GetAppearanceLeaderMesh());
	TestEqual(TEXT("hand bone"), Weapon->GetRootComponent()->GetAttachSocketName(), Hand.Bone);
	TestTrue(TEXT("hand offset location"), Weapon->GetRootComponent()->GetRelativeLocation().Equals(Hand.Offset.GetLocation(), 0.01f));
	TestTrue(TEXT("hand offset rotation"), Weapon->GetRootComponent()->GetRelativeRotation().Equals(Hand.Offset.Rotator(), 0.01f));

	// 보이는 몸에 자리가 없는 넣는 소켓(pelvis)은 숨은 메시로 돌아간다
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("pelvis");
	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	TestTrue(TEXT("unmapped holster stays on the hidden mesh"), Weapon->GetRootComponent()->GetAttachParent() == Rig.Hero->GetMesh());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponHolsterOnVisibleBackTest, "DungeonCrawler.Weapon.HolsteredWeaponFollowsVisibleBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponHolsterOnVisibleBackTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("AxeBackSocket");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));
	UStaticMeshComponent* Scabbard = Weapon->GetScabbardMesh();
	Scabbard->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));

	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	const FWarriorVisibleAttachPoint& Back = Rig.Hero->VisibleAttachPoints.FindChecked(TEXT("AxeBackSocket"));
	TestTrue(TEXT("parent is the visible leader mesh"), Weapon->GetRootComponent()->GetAttachParent() == Rig.Hero->GetAppearanceLeaderMesh());
	TestEqual(TEXT("back bone"), Weapon->GetRootComponent()->GetAttachSocketName(), Back.Bone);
	TestTrue(TEXT("holster offset over the back point"), Weapon->GetRootComponent()->GetRelativeLocation().Equals((Weapon->HeroWeaponData.HolsteredOffset * Back.Offset).GetLocation(), 0.01f));
	TestTrue(TEXT("scabbard stays on the same visible bone"), Scabbard->GetAttachParent() == Rig.Hero->GetAppearanceLeaderMesh() && Scabbard->GetAttachSocketName() == Back.Bone);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwingHitsAllTest, "DungeonCrawler.Weapon.SwingContinuesAfterHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwingHitsAllTest::RunTest(const FString& Parameters)
{
	const TPair<const TCHAR*, const TCHAR*> Attacks[] = {
		{ AxeClassPath, TEXT("/Game/PlayerCharacter/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Axe.GA_Hero_LightAttack_Axe_C") },
		{ AxeClassPath, TEXT("/Game/PlayerCharacter/GamePlayAbility/HeavyAttack/GA_Hero_HeavyAttack_Axe.GA_Hero_HeavyAttack_Axe_C") },
		{ SwordClassPath, TEXT("/Game/PlayerCharacter/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Sword.GA_Hero_LightAttack_Sword_C") },
		{ SwordClassPath, TEXT("/Game/PlayerCharacter/GamePlayAbility/HeavyAttack/GA_Hero_HeavyAttack_Sword.GA_Hero_HeavyAttack_Sword_C") },
	};
	for (const TPair<const TCHAR*, const TCHAR*>& Attack : Attacks)
	{
		const FDrawnWeaponRig Rig(Attack.Key);
		const AWarriorTestEnemyCharacter* First = Rig.SpawnTarget(FVector(150.f, -50.f, 0.f));
		const AWarriorTestEnemyCharacter* Second = Rig.SpawnTarget(FVector(150.f, 50.f, 0.f));
		const FString Name = FPaths::GetBaseFilename(Attack.Value);

		const FGameplayAbilitySpecHandle Handle = Rig.Activate(Attack.Value);
		if (!TestTrue(Name + TEXT(" starts"), Handle.IsValid()))
		{
			continue;
		}
		for (const AWarriorTestEnemyCharacter* Target : { First, Second })
		{
			Rig.SendMeleeHit(const_cast<AWarriorTestEnemyCharacter*>(Target));
			TestTrue(Name + TEXT(" keeps swinging after the hit"), Rig.IsActive(Handle));
			TestTrue(Name + TEXT(" damages every enemy it touches"),
				Target->GetAbilitySystemComponent()->GetNumericAttribute(UWarriorAttributeSet::GetCurrentHealthAttribute()) < 100.f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwapDrawnRedrawsTest, "DungeonCrawler.Weapon.SwapWhileDrawnDrawsNewWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwapDrawnRedrawsTest::RunTest(const FString& Parameters)
{
	const FDrawnWeaponRig Rig(AxeClassPath);
	const FGameplayAbilitySpecHandle Draw = Rig.Give(TEXT("/Game/PlayerCharacter/GamePlayAbility/Equipping/GA_Hero_EquipAxe.GA_Hero_EquipAxe_C"));
	const FGameplayAbilitySpecHandle Stow = Rig.Give(TEXT("/Game/PlayerCharacter/GamePlayAbility/Equipping/GA_Hero_UnequipAxe.GA_Hero_UnequipAxe_C"));
	const FGameplayAbilitySpecHandle AxeAttack = Rig.Give(TEXT("/Game/PlayerCharacter/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Axe.GA_Hero_LightAttack_Axe_C"));
	Rig.Weapon->AssignGrantedAbilitySpecHandles({ Stow, AxeAttack });

	TestTrue(TEXT("Swap accepted while drawn"), Rig.Equipment()->Equip(MakeWeaponItem(TEXT("DA_Item_Sword"))));
	const AWarriorHeroWeapon* Sword = Rig.CarriedWeapon();
	if (!TestTrue(TEXT("Carries the sword"), Sword && Sword->GetClass()->GetPathName() == SwordClassPath))
	{
		return true;
	}
	TestFalse(TEXT("Axe destroyed"), IsValid(Rig.Weapon));
	TestNull(TEXT("Axe abilities taken back"), Rig.ASC->FindAbilitySpecFromHandle(AxeAttack));
	TestTrue(TEXT("Drawing the sword by itself"), Rig.IsActive(Draw));

	FGameplayEventData Data;
	Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Equip_Axe, &Data);
	TestTrue(TEXT("Sword in hand"), Rig.Combat()->GetHeroCurrentEquippedWeapon() == Sword);
	TestFalse(TEXT("Sword abilities granted"), Sword->GetGrantedAbilitySpecHandles().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponUnequipInterruptedTest, "DungeonCrawler.Weapon.InterruptedUnequipKeepsWeaponDrawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponUnequipInterruptedTest::RunTest(const FString& Parameters)
{
	const FDrawnWeaponRig Rig(AxeClassPath);
	const TCHAR* UnequipPath = TEXT("/Game/PlayerCharacter/GamePlayAbility/Equipping/GA_Hero_UnequipAxe.GA_Hero_UnequipAxe_C");
	const FGameplayAbilitySpecHandle Handle = Rig.Activate(UnequipPath);
	if (!TestTrue(TEXT("unequip starts"), Handle.IsValid()))
	{
		return true;
	}

	// 등에 거는 이벤트가 오기 전에 피격이 능력을 끊은 상황
	Rig.ASC->CancelAbilityHandle(Handle);
	TestTrue(TEXT("weapon still in hand"), Rig.Combat()->GetHeroCurrentEquippedWeapon() == Rig.Weapon);

	Rig.ASC->TryActivateAbility(Handle);
	FGameplayEventData Data;
	Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Unequip_Axe, &Data);
	TestNull(TEXT("holstered weapon is no longer the current one"), Rig.Combat()->GetHeroCurrentEquippedWeapon());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponCollisionWithoutWeaponTest, "DungeonCrawler.Weapon.CollisionToggleWithoutWeaponIsIgnored",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponCollisionWithoutWeaponTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	Rig.Combat()->ToggleWeaponCollision(true);
	Rig.Combat()->ToggleWeaponCollision(false);
	TestNull(TEXT("no weapon and no crash"), Rig.Combat()->GetHeroCurrentEquippedWeapon());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
