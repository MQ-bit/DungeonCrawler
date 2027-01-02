#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "AnimInstances/Hero/WarriorHeroLinkedAnimLayer.h"
#include "AnimNotifies/WarriorAnimNotifies.h"
#include "Components/BoxComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/Stamina/HeroStaminaComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Items/WarriorItemDefinition.h"
#include "Tests/WarriorTestAbilities.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorControlHints.h"

namespace
{
	using WarriorTests::FHeroTestRig;

	// Content/DungeonCrawler/Items/Definitions의 테스트용 무기: 네이티브 AWarriorHeroWeapon을 쓰고 데미지는 20과 30
	const TCHAR* TestWeaponName = TEXT("DA_Item_Weapon_Test");
	const TCHAR* TestHeavyWeaponName = TEXT("DA_Item_Weapon_Test_Heavy");

	FWarriorItemInstance MakeWeaponItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}

	const TCHAR* AxeClassPath = TEXT("/Game/DungeonCrawler/Characters/Hero/HeroWeapon/BP_HeroAxe_Starter.BP_HeroAxe_Starter_C");
	const TCHAR* SwordClassPath = TEXT("/Game/DungeonCrawler/Characters/Hero/HeroWeapon/BP_HeroSword.BP_HeroSword_C");

	/** 실제 무기 블루프린트를 손에 들고 몽타주를 재생할 수 있는 주인공. 월드를 틱하지 않으므로 몽타주는 첫 프레임에 머문다. */
	struct FDrawnWeaponRig : FHeroTestRig
	{
		UAbilitySystemComponent* ASC = nullptr;
		AWarriorHeroWeapon* Weapon = nullptr;

		explicit FDrawnWeaponRig(const TCHAR* WeaponClassPath)
		{
			Hero->GetMesh()->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/Appearance/Bare/SKM_Body.SKM_Body")));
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
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("thigh_l");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));

	// 손에 쥔 상태(다른 소켓, 오프셋 없음)에서 넣어도 넣는 자리로 돌아가야 한다
	Weapon->AttachToComponent(Rig.Hero->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("AxeRightHandSocket"));
	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	TestEqual(TEXT("holster socket"), Weapon->GetRootComponent()->GetAttachSocketName(), FName(TEXT("thigh_l")));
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
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("thigh_l");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));
	UStaticMeshComponent* Scabbard = Weapon->GetScabbardMesh();
	Scabbard->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Scabbard->SetRelativeLocation(FVector(0.f, 0.f, 30.f));

	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	const FVector SheathedLocation = Scabbard->GetComponentLocation();

	// 칼을 손으로 옮겨도 칼집은 넣어 둔 자리에 남아야 한다
	Weapon->AttachToComponent(Rig.Hero->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("AxeRightHandSocket"));
	TestTrue(TEXT("scabbard parent is the body"), Scabbard->GetAttachParent() == Rig.Hero->GetMesh());
	TestEqual(TEXT("scabbard socket"), Scabbard->GetAttachSocketName(), FName(TEXT("thigh_l")));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponDrawnOnHandTest, "DungeonCrawler.Weapon.DrawnWeaponSnapsToHandSocket",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponDrawnOnHandTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->AttachBlendTime = 0.f;
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FRotator(10.f, 20.f, 30.f), FVector(11.f, 15.f, -15.f));
	Weapon->AttachToHolster(Rig.Hero->GetMesh());

	Rig.Hero->AttachWeaponToHand(Weapon);

	const USceneComponent* Root = Weapon->GetRootComponent();
	TestTrue(TEXT("on the body"), Root->GetAttachParent() == Rig.Hero->GetMesh());
	TestEqual(TEXT("hand socket"), Root->GetAttachSocketName(), FName(TEXT("AxeRightHandSocket")));
	TestTrue(TEXT("holster offset does not stay on"), Root->GetRelativeLocation().IsNearlyZero(0.01f) && Root->GetRelativeRotation().IsNearlyZero(0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBodySocketsTest, "DungeonCrawler.Weapon.BodyHasTheSocketsWeaponsUse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBodySocketsTest::RunTest(const FString& Parameters)
{
	const AWarriorHeroCharacter* Hero = LoadClass<AWarriorHeroCharacter>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/BP_HeroCharacter.BP_HeroCharacter_C"))->GetDefaultObject<AWarriorHeroCharacter>();
	const USkeletalMesh* Body = Hero->GetMesh()->GetSkeletalMeshAsset();
	if (!TestNotNull(TEXT("body mesh"), Body))
	{
		return true;
	}
	// 소켓이 없으면 무기가 조용히 발밑에 붙는다
	for (const TCHAR* Socket : { TEXT("AxeRightHandSocket"), TEXT("MagicShieldSocket"), TEXT("AxeBackSocket"), TEXT("WeaponTrailSocket") })
	{
		TestNotNull(Socket, Body->FindSocket(Socket));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponAttachBlendTest, "DungeonCrawler.Weapon.AttachBlendStartsInPlaceAndEndsAtHand",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponAttachBlendTest::RunTest(const FString& Parameters)
{
	const FHeroTestRig Rig;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	Weapon->AttachBlendTime = 0.2f;
	Weapon->HeroWeaponData.HolsteredSocketName = TEXT("AxeBackSocket");
	Weapon->HeroWeaponData.HolsteredOffset = FTransform(FVector(11.f, 15.f, -15.f));
	Weapon->AttachToHolster(Rig.Hero->GetMesh());
	const FVector HolsteredLocation = Weapon->GetActorLocation();

	// 옮겨 붙는 순간에는 넣어 둔 자리에 그대로 있어야 무기가 튀지 않는다
	Rig.Hero->AttachWeaponToHand(Weapon);
	TestTrue(TEXT("starts where it was holstered"), Weapon->GetActorLocation().Equals(HolsteredLocation, 0.1f));
	TestFalse(TEXT("not at the hand yet"), Weapon->GetRootComponent()->GetRelativeLocation().IsNearlyZero(0.01f));

	Weapon->Tick(0.2f);
	TestTrue(TEXT("ends at the hand socket"), Weapon->GetRootComponent()->GetRelativeLocation().IsNearlyZero(0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwingHitsAllTest, "DungeonCrawler.Weapon.SwingContinuesAfterHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwingHitsAllTest::RunTest(const FString& Parameters)
{
	const TPair<const TCHAR*, const TCHAR*> Attacks[] = {
		{ AxeClassPath, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Axe.GA_Hero_LightAttack_Axe_C") },
		{ AxeClassPath, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/HeavyAttack/GA_Hero_HeavyAttack_Axe.GA_Hero_HeavyAttack_Axe_C") },
		{ SwordClassPath, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Sword.GA_Hero_LightAttack_Sword_C") },
		{ SwordClassPath, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/HeavyAttack/GA_Hero_HeavyAttack_Sword.GA_Hero_HeavyAttack_Sword_C") },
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
	const FGameplayAbilitySpecHandle Draw = Rig.Give(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_EquipAxe.GA_Hero_EquipAxe_C"));
	const FGameplayAbilitySpecHandle Stow = Rig.Give(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_UnequipAxe.GA_Hero_UnequipAxe_C"));
	const FGameplayAbilitySpecHandle AxeAttack = Rig.Give(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Axe.GA_Hero_LightAttack_Axe_C"));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponControlHintsTest, "DungeonCrawler.Weapon.ControlHintsFollowWhatThePlayerDoes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponControlHintsTest::RunTest(const FString& Parameters)
{
	const FDrawnWeaponRig Rig(AxeClassPath);
	FWarriorControlHints Hints;
	const FText Goal = Hints.GetText();
	Hints.Update(*Rig.Hero, FWarriorControlHints::GoalSeconds - 0.1f);
	TestTrue(TEXT("the goal stays long enough to read"), Hints.GetText().EqualTo(Goal));
	Hints.Update(*Rig.Hero, 0.2f);
	const FText Draw = Hints.GetText();
	TestFalse(TEXT("then the controls"), Draw.EqualTo(Goal));

	Rig.Combat()->CurrentEquippedWeaponTag = FGameplayTag();
	Hints.Update(*Rig.Hero, FWarriorControlHints::StepSeconds * 3.f);
	TestTrue(TEXT("waits until the weapon is drawn"), Hints.GetText().EqualTo(Draw));

	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
	Hints.Update(*Rig.Hero, 0.1f);
	const FText Attack = Hints.GetText();
	TestFalse(TEXT("drawing moves on"), Attack.EqualTo(Draw));
	Hints.Update(*Rig.Hero, 0.1f);
	TestTrue(TEXT("stays until the player attacks"), Hints.GetText().EqualTo(Attack));

	const FGameplayAbilitySpecHandle Swing = Rig.Activate(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Axe.GA_Hero_LightAttack_Axe_C"));
	TestTrue(TEXT("swinging"), Rig.IsActive(Swing));
	Hints.Update(*Rig.Hero, 0.1f);
	TestFalse(TEXT("attacking moves on"), Hints.GetText().EqualTo(Attack));

	for (int32 Left = 0; Left < 3; ++Left)
	{
		TestFalse(TEXT("not finished yet"), Hints.IsFinished());
		Hints.Update(*Rig.Hero, FWarriorControlHints::StepSeconds);
	}
	TestTrue(TEXT("steps the player cannot do time out"), Hints.IsFinished() && Hints.GetText().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponEquipPlaysToEndTest, "DungeonCrawler.Weapon.DrawAndStowPlayToTheEnd",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponEquipPlaysToEndTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* WeaponClassPath : { AxeClassPath, SwordClassPath })
	{
		const FDrawnWeaponRig Rig(WeaponClassPath);
		const FString Name = FPaths::GetBaseFilename(WeaponClassPath);
		FGameplayEventData Data;

		// 능력이 끝나면 몽타주도 멈추므로, 무기를 옮겨 붙인 뒤에도 능력이 살아 있어야 동작이 끝까지 나온다
		const FGameplayAbilitySpecHandle Stow = Rig.Activate(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_UnequipAxe.GA_Hero_UnequipAxe_C"));
		Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Unequip_Axe, &Data);
		TestNull(Name + TEXT(" holstered"), Rig.Combat()->GetHeroCurrentEquippedWeapon());
		TestTrue(Name + TEXT(" stow motion keeps playing"), Rig.IsActive(Stow));
		Rig.ASC->CancelAbilityHandle(Stow);

		const FGameplayAbilitySpecHandle Draw = Rig.Activate(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_EquipAxe.GA_Hero_EquipAxe_C"));
		Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Equip_Axe, &Data);
		TestTrue(Name + TEXT(" in hand"), Rig.Combat()->GetHeroCurrentEquippedWeapon() == Rig.Weapon);
		TestTrue(Name + TEXT(" draw motion keeps playing"), Rig.IsActive(Draw));

		const TArray<FGameplayAbilitySpecHandle> Granted = Rig.Weapon->GetGrantedAbilitySpecHandles();
		const auto FindGranted = [&Rig, &Granted](const FGameplayTag& Tag)
		{
			const FGameplayAbilitySpecHandle* Found = Granted.FindByPredicate([&Rig, &Tag](const FGameplayAbilitySpecHandle& Handle)
			{
				const FGameplayAbilitySpec* Spec = Rig.ASC->FindAbilitySpecFromHandle(Handle);
				return Spec && Spec->Ability->GetAssetTags().HasTag(Tag);
			});
			return Found ? *Found : FGameplayAbilitySpecHandle();
		};

		// 쥔 뒤의 남은 동작 때문에 첫 공격이 씹히면 안 된다
		const FGameplayAbilitySpecHandle Attack = FindGranted(WarriorGameplayTags::Player_Ability_Attack_Light_Axe);
		TestTrue(Name + TEXT(" can attack right after grabbing"), Rig.ASC->TryActivateAbility(Attack));
		TestFalse(Name + TEXT(" attack cuts the rest of the draw"), Rig.IsActive(Draw));
		Rig.ASC->CancelAbilityHandle(Attack);

		// 게임에서 넣기 능력은 무기가 준 것이라, 걸면서 무기 능력을 거둘 때 함께 지워지면 동작이 끊긴다
		const FGameplayAbilitySpecHandle OwnStow = FindGranted(WarriorGameplayTags::Player_Ability_Unequip_Axe);
		TestTrue(Name + TEXT(" own stow starts"), Rig.ASC->TryActivateAbility(OwnStow));
		Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Unequip_Axe, &Data);
		TestNull(Name + TEXT(" holstered by its own ability"), Rig.Combat()->GetHeroCurrentEquippedWeapon());
		TestNull(Name + TEXT(" attack is taken back"), Rig.ASC->FindAbilitySpecFromHandle(Attack));
		TestTrue(Name + TEXT(" own stow motion keeps playing"), Rig.IsActive(OwnStow));
		Rig.ASC->CancelAbilityHandle(OwnStow);
		TestNull(Name + TEXT(" own stow is taken back when it ends"), Rig.ASC->FindAbilitySpecFromHandle(OwnStow));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponShieldChangesGripTest, "DungeonCrawler.Weapon.ShieldChangesGrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponShieldChangesGripTest::RunTest(const FString& Parameters)
{
	const FWarriorItemInstance Spear = MakeWeaponItem(TEXT("DA_Item_Spear_Short"));
	const FWarriorItemInstance Shield = MakeWeaponItem(TEXT("DA_Item_Shield_Test"));
	const AWarriorHeroWeapon* Defaults = GetDefault<AWarriorHeroWeapon>(LoadClass<AWarriorHeroWeapon>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/HeroWeapon/BP_HeroSpear_Short.BP_HeroSpear_Short_C")));
	const UClass* ShieldLayer = Defaults->HeroWeaponData.WeaponAnimLayerToLink;
	const UClass* UnshieldedLayer = Defaults->UnshieldedWeaponData.WeaponAnimLayerToLink;
	if (!TestTrue(TEXT("the two grips differ"), UnshieldedLayer && ShieldLayer != UnshieldedLayer))
	{
		return true;
	}

	for (const TArray<FWarriorItemInstance>& Order : { TArray<FWarriorItemInstance>{ Shield, Spear }, TArray<FWarriorItemInstance>{ Spear, Shield } })
	{
		const FHeroTestRig Rig;
		TestEqual(TEXT("nothing returned, the shield fits"), Rig.Equipment()->InitializeLoadout(Order).Num(), 0);
		TestTrue(TEXT("shield grip in either order"), Rig.CarriedWeapon()->HeroWeaponData.WeaponAnimLayerToLink == ShieldLayer);
	}

	const FDrawnWeaponRig Rig(AxeClassPath);
	const FGameplayAbilitySpecHandle Draw = Rig.Give(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_EquipAxe.GA_Hero_EquipAxe_C"));
	Rig.Give(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_UnequipAxe.GA_Hero_UnequipAxe_C"));
	const FGameplayEventData Data;
	TestTrue(TEXT("spear equipped"), Rig.Equipment()->Equip(Spear));
	Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Equip_Axe, &Data);
	const AWarriorHeroWeapon* Weapon = Rig.CarriedWeapon();
	TestTrue(TEXT("unshielded grip"), Weapon->HeroWeaponData.WeaponAnimLayerToLink == UnshieldedLayer);
	TestFalse(TEXT("cannot guard without the shield"), Rig.Equipment()->CanGuard());
	TestEqual(TEXT("damage scaled by the grip"), Rig.Combat()->GetHeroCurrentEquippWeaponDamageAtLevel(1.f), Weapon->ItemBaseDamage * Defaults->UnshieldedWeaponData.DamageScale);

	TestTrue(TEXT("shield accepted while drawn"), Rig.Equipment()->Equip(Shield));
	TestTrue(TEXT("guards with the shield"), Rig.Equipment()->CanGuard());
	TestTrue(TEXT("same weapon, shield grip"), Rig.CarriedWeapon() == Weapon && Weapon->HeroWeaponData.WeaponAnimLayerToLink == ShieldLayer);
	TestTrue(TEXT("drawn again by itself"), Rig.IsActive(Draw));
	Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Equip_Axe, &Data);
	TestTrue(TEXT("back in hand"), Rig.Combat()->GetHeroCurrentEquippedWeapon() == Weapon);

	Rig.ASC->AddLooseGameplayTag(WarriorGameplayTags::Player_Status_Rolling);
	TestFalse(TEXT("shield stays on while busy"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Shield));
	TestTrue(TEXT("grip untouched"), Weapon->HeroWeaponData.WeaponAnimLayerToLink == ShieldLayer);
	Rig.ASC->RemoveLooseGameplayTag(WarriorGameplayTags::Player_Status_Rolling);

	TestTrue(TEXT("shield taken off while drawn"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Shield));
	TestTrue(TEXT("unshielded grip again"), Weapon->HeroWeaponData.WeaponAnimLayerToLink == UnshieldedLayer);
	TestTrue(TEXT("drawing again"), Rig.IsActive(Draw));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSprintAttackTest, "DungeonCrawler.Weapon.SprintAttackUsesWeaponMontage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSprintAttackTest::RunTest(const FString& Parameters)
{
	const FDrawnWeaponRig Rig(SwordClassPath);
	UWarriorAbilitySystemComponent* ASC = CastChecked<UWarriorAbilitySystemComponent>(Rig.ASC);
	FGameplayAbilitySpec Spec(UWarriorTestLightAttackAbility::StaticClass());
	Spec.GetDynamicSpecSourceTags().AddTag(WarriorGameplayTags::InputTag_LightAttack_Axe);
	const FGameplayAbilitySpecHandle Attack = ASC->GiveAbility(Spec);
	UAnimMontage* Plain = NewObject<UAnimMontage>();

	ASC->OnAbilityInputPressed(WarriorGameplayTags::InputTag_LightAttack_Axe);
	TestTrue(TEXT("standing: the plain attack"), Rig.Combat()->GetMoveAttackMontageOr(Plain) == Plain);
	ASC->CancelAbilityHandle(Attack);

	Rig.Hero->GetCharacterMovement()->Velocity = FVector(600.f, 0.f, 0.f);
	Rig.Hero->FindComponentByClass<UHeroStaminaComponent>()->SetSprintHeld(true);
	ASC->OnAbilityInputPressed(WarriorGameplayTags::InputTag_LightAttack_Axe);
	TestTrue(TEXT("sprinting: the weapon's sprint attack"), Rig.Weapon->HeroWeaponData.SprintAttackMontage
		&& Rig.Combat()->GetMoveAttackMontageOr(Plain) == Rig.Weapon->HeroWeaponData.SprintAttackMontage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponMoveAttackAssetsTest, "DungeonCrawler.Weapon.EveryWeaponHasMoveAttacks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponMoveAttackAssetsTest::RunTest(const FString& Parameters)
{
	const auto CheckMontage = [this](const FString& Name, const UAnimMontage* Montage)
	{
		if (!TestNotNull(*Name, Montage))
		{
			return;
		}
		float HitEnd = 0.f;
		float Link = 0.f;
		for (const FAnimNotifyEvent& Event : Montage->Notifies)
		{
			if (Event.NotifyStateClass && Event.NotifyStateClass->GetClass()->GetName().Contains(TEXT("ToggleWeaponCollision")))
			{
				HitEnd = FMath::Max(HitEnd, Event.GetEndTriggerTime());
			}
			else if (Event.Notify && Event.Notify->IsA<UAnimNotify_ComboLink>())
			{
				Link = Event.GetTriggerTime();
			}
		}
		const float BlendOutStart = Montage->GetPlayLength() - Montage->BlendOut.GetBlendTime() * Montage->RateScale;
		TestTrue(Name + TEXT(": hits, then links before the blend out"), HitEnd > 0.f && Link >= HitEnd && Link < BlendOutStart);
	};
	struct FCase { const TCHAR* Blueprint; bool bGreat; };
	for (const FCase& Case : { FCase{ TEXT("BP_HeroAxe_Starter"), false }, { TEXT("BP_HeroAxe_Heavy"), false }, { TEXT("BP_HeroAxe_Swift"), false },
		{ TEXT("BP_HeroSword"), false }, { TEXT("BP_HeroSpear_Short"), false }, { TEXT("BP_HeroGreatsword"), true }, { TEXT("BP_HeroGreatAxe"), true }, { TEXT("BP_HeroSpear_Long"), true } })
	{
		const FString Name = Case.Blueprint;
		const AWarriorHeroWeapon* Weapon = GetDefault<AWarriorHeroWeapon>(LoadClass<AWarriorHeroWeapon>(nullptr, *FString::Printf(TEXT("/Game/DungeonCrawler/Characters/Hero/HeroWeapon/%s.%s_C"), *Name, *Name)));
		CheckMontage(Name + TEXT(" sprint"), Weapon->HeroWeaponData.SprintAttackMontage);
		CheckMontage(Name + TEXT(" roll"), Weapon->HeroWeaponData.RollAttackMontage);
		if (Case.bGreat)
		{
			CheckMontage(Name + TEXT(" skill"), Weapon->HeroWeaponData.SkillMontage);
			continue;
		}
		TestNull(*(Name + TEXT(" with a shield keeps Q for the shield charge")), Weapon->HeroWeaponData.SkillMontage.Get());
		CheckMontage(Name + TEXT(" unshielded sprint"), Weapon->UnshieldedWeaponData.SprintAttackMontage);
		CheckMontage(Name + TEXT(" unshielded roll"), Weapon->UnshieldedWeaponData.RollAttackMontage);
		CheckMontage(Name + TEXT(" unshielded skill"), Weapon->UnshieldedWeaponData.SkillMontage);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSwapDuringDrawTailTest, "DungeonCrawler.Weapon.SwapRightAfterGrabbing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSwapDuringDrawTailTest::RunTest(const FString& Parameters)
{
	const FDrawnWeaponRig Rig(AxeClassPath);
	Rig.Give(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_UnequipAxe.GA_Hero_UnequipAxe_C"));
	const FGameplayAbilitySpecHandle Draw = Rig.Activate(TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_EquipAxe.GA_Hero_EquipAxe_C"));
	FGameplayEventData Data;
	Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Equip_Axe, &Data);

	// 이미 쥐었으니 꺼내는 동작이 남아 있어도 바꿀 수 있다
	TestTrue(TEXT("Swap accepted right after grabbing"), Rig.Equipment()->Equip(MakeWeaponItem(TEXT("DA_Item_Sword"))));
	TestTrue(TEXT("Drawing the sword"), Rig.IsActive(Draw));

	// 새 무기를 아직 쥐지 않았으면 바꿀 수 없다
	TestFalse(TEXT("Swap rejected before grabbing"), Rig.Equipment()->Equip(MakeWeaponItem(TestWeaponName)));
	Rig.ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Equip_Axe, &Data);
	const AWarriorHeroWeapon* Sword = Rig.CarriedWeapon();
	TestTrue(TEXT("Sword in hand"), Sword && Sword->GetClass()->GetPathName() == SwordClassPath && Rig.Combat()->GetHeroCurrentEquippedWeapon() == Sword);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponComboRestartsTest, "DungeonCrawler.Weapon.ComboRestartsFromFirstAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponComboRestartsTest::RunTest(const FString& Parameters)
{
	struct FCombo
	{
		const TCHAR* Weapon;
		const TCHAR* Ability;
		TArray<int32> Expected;
	};
	const FCombo Combos[] = {
		{ AxeClassPath, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Axe.GA_Hero_LightAttack_Axe_C"), { 1, 2, 3, 4, 1, 2 } },
		{ SwordClassPath, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/LightAttack/GA_Hero_LightAttack_Sword.GA_Hero_LightAttack_Sword_C"), { 1, 2, 3, 1, 2 } },
		{ AxeClassPath, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/HeavyAttack/GA_Hero_HeavyAttack_Axe.GA_Hero_HeavyAttack_Axe_C"), { 1, 2, 1, 2 } },
	};
	for (const FCombo& Combo : Combos)
	{
		const FDrawnWeaponRig Rig(Combo.Weapon);
		const FGameplayAbilitySpecHandle Handle = Rig.Give(Combo.Ability);
		TArray<int32> Played;
		for (int32 Index = 0; Index < Combo.Expected.Num(); ++Index)
		{
			Rig.ASC->TryActivateAbility(Handle);
			const UGameplayAbility* Ability = Rig.ASC->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance();
			const FIntProperty* UsedCombo = Ability ? FindFProperty<FIntProperty>(Ability->GetClass(), TEXT("UsedComboCount")) : nullptr;
			Played.Add(UsedCombo ? UsedCombo->GetPropertyValue_InContainer(Ability) : INDEX_NONE);
			Rig.ASC->CancelAbilityHandle(Handle);
		}
		TestTrue(FString::Printf(TEXT("%s plays %s"), *FPaths::GetBaseFilename(Combo.Ability), *FString::JoinBy(Played, TEXT(" "), [](int32 Count) { return FString::FromInt(Count); })), Played == Combo.Expected);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponUnequipInterruptedTest, "DungeonCrawler.Weapon.InterruptedUnequipKeepsWeaponDrawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponUnequipInterruptedTest::RunTest(const FString& Parameters)
{
	const FDrawnWeaponRig Rig(AxeClassPath);
	const TCHAR* UnequipPath = TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayAbility/Equipping/GA_Hero_UnequipAxe.GA_Hero_UnequipAxe_C");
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorShieldHitPointTest, "DungeonCrawler.Weapon.ShieldHitShowsAtTheShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorShieldHitPointTest::RunTest(const FString& Parameters)
{
	const FDrawnWeaponRig Rig(SwordClassPath);
	const AActor* Target = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(FVector(300.f, 0.f, 0.f), FRotator::ZeroRotator);
	UBoxComponent* Shield = Rig.Hero->GetShieldCollisionBox();
	Shield->SetWorldLocation(FVector(0.f, -300.f, 0.f));
	Rig.Weapon->GetWeaponCollisionBox()->SetWorldLocation(FVector(0.f, 300.f, 0.f));

	TestTrue(TEXT("a slash sparks at the blade"), Rig.Combat()->GetHitPoint(*Target).Y > 0.f);
	Shield->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TestTrue(TEXT("a shield bash sparks at the shield"), Rig.Combat()->GetHitPoint(*Target).Y < 0.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
