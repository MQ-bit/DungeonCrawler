#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/Abilities/HeroGameplayAbility_ShieldCharge.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_WarCry.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_WeaponSkill.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Items/WarriorItemDefinition.h"
#include "Tests/WarriorTestAbilities.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"

namespace
{
	FWarriorItemInstance MakeSkillItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}

	struct FSkillRig : WarriorTests::FHeroTestRig
	{
		UAbilitySystemComponent* ASC = nullptr;

		FSkillRig()
		{
			ASC = Hero->GetAbilitySystemComponent();
			ASC->InitAbilityActorInfo(Hero, Hero);
		}

		AWarriorTestEnemyCharacter* SpawnEnemy(const FVector& Location) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AWarriorTestEnemyCharacter* Enemy = World->SpawnActor<AWarriorTestEnemyCharacter>(Location, FRotator::ZeroRotator, Params);
			Enemy->GetAbilitySystemComponent()->InitAbilityActorInfo(Enemy, Enemy);
			return Enemy;
		}

		void SetMana(float Current) const
		{
			ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxManaAttribute(), 100.f);
			ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentManaAttribute(), Current);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWarCryTest, "DungeonCrawler.Skill.WarCryFlinchesNearbyAndBuffs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWarCryTest::RunTest(const FString& Parameters)
{
	const FSkillRig Rig;
	Rig.ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetAttackPowerAttribute(), 10.f);
	const AWarriorTestEnemyCharacter* Near = Rig.SpawnEnemy(FVector(500.f, 0.f, 0.f));
	const AWarriorTestEnemyCharacter* Far = Rig.SpawnEnemy(FVector(0.f, 700.f, 0.f));

	TestEqual(TEXT("one enemy in range"), UHeroGameplayAbility_WarCry::ApplyWarCry(Rig.Hero, 600.f), 1);
	TestTrue(TEXT("near enemy flinches"), Near->GetAbilitySystemComponent()->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Staggered));
	TestFalse(TEXT("far enemy untouched"), Far->GetAbilitySystemComponent()->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Staggered));
	TestEqual(TEXT("attack power +20%"), Rig.ASC->GetNumericAttribute(UWarriorAttributeSet::GetAttackPowerAttribute()), 12.f);
	TestTrue(TEXT("war cry status"), Rig.ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_WarCry));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorSkillManaTest, "DungeonCrawler.Skill.NeedsManaAndStartsCooldown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorSkillManaTest::RunTest(const FString& Parameters)
{
	const FSkillRig Rig;
	const FGameplayAbilitySpecHandle Handle = Rig.ASC->GiveAbility(FGameplayAbilitySpec(UHeroGameplayAbility_WarCry::StaticClass()));
	const UGameplayAbility* WarCry = GetDefault<UHeroGameplayAbility_WarCry>();

	Rig.SetMana(20.f);
	TestFalse(TEXT("20 mana is not enough for 40"), WarCry->CanActivateAbility(Handle, Rig.ASC->AbilityActorInfo.Get()));
	Rig.SetMana(50.f);
	TestTrue(TEXT("50 mana is enough"), WarCry->CanActivateAbility(Handle, Rig.ASC->AbilityActorInfo.Get()));

	TestTrue(TEXT("activates"), Rig.ASC->TryActivateAbility(Handle));
	TestEqual(TEXT("mana paid"), Rig.ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute()), 10.f);
	TestTrue(TEXT("cooldown running"), Rig.ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Cooldown_Skill_WarCry));
	TestFalse(TEXT("no buff until the shout in the montage"), Rig.ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_WarCry));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorShieldChargeDrawnTest, "DungeonCrawler.Skill.ShieldChargeNeedsDrawnWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorShieldChargeDrawnTest::RunTest(const FString& Parameters)
{
	const FSkillRig Rig;
	Rig.SetMana(100.f);
	const FGameplayAbilitySpecHandle Handle = Rig.ASC->GiveAbility(FGameplayAbilitySpec(UHeroGameplayAbility_ShieldCharge::StaticClass()));
	const UGameplayAbility* Charge = GetDefault<UHeroGameplayAbility_ShieldCharge>();

	Rig.Equipment()->Equip(MakeSkillItem(TEXT("DA_Item_Shield_Test")));
	TestFalse(TEXT("shield on the back: no charge"), Charge->CanActivateAbility(Handle, Rig.ASC->AbilityActorInfo.Get()));
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
	TestTrue(TEXT("weapon drawn: charge"), Charge->CanActivateAbility(Handle, Rig.ASC->AbilityActorInfo.Get()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorShieldChargeNeedsShieldTest, "DungeonCrawler.Skill.ShieldChargeNeedsShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorShieldChargeNeedsShieldTest::RunTest(const FString& Parameters)
{
	const FSkillRig Rig;
	Rig.SetMana(100.f);
	const FGameplayAbilitySpecHandle Handle = Rig.ASC->GiveAbility(FGameplayAbilitySpec(UHeroGameplayAbility_ShieldCharge::StaticClass()));
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;

	TestFalse(TEXT("no shield: no charge"), Rig.ASC->TryActivateAbility(Handle));
	TestEqual(TEXT("mana kept"), Rig.ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute()), 100.f);

	// HUD가 Q를 못 쓰는 기술로 보이는 근거
	const UHeroGameplayAbility_ShieldCharge* Charge = GetDefault<UHeroGameplayAbility_ShieldCharge>();
	TestFalse(TEXT("no shield: reported as missing equipment"), Charge->HasRequiredEquipment(*Rig.Hero));
	FWarriorItemInstance Shield;
	Shield.InstanceId = FGuid::NewGuid();
	Shield.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Shield_Test"));
	Rig.Equipment()->Equip(Shield);
	TestTrue(TEXT("shield worn: equipment ok"), Charge->HasRequiredEquipment(*Rig.Hero));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSkillGripTest, "DungeonCrawler.Skill.WeaponSkillOnlyWithoutShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSkillGripTest::RunTest(const FString& Parameters)
{
	const FSkillRig Rig;
	Rig.SetMana(100.f);
	const UHeroGameplayAbility_WeaponSkill* Skill = GetDefault<UHeroGameplayAbility_WeaponSkill>();
	const UHeroGameplayAbility_ShieldCharge* Charge = GetDefault<UHeroGameplayAbility_ShieldCharge>();
	const FGameplayAbilitySpecHandle Handle = Rig.ASC->GiveAbility(FGameplayAbilitySpec(Skill->GetClass()));
	const auto CanUse = [&]() { return Skill->CanActivateAbility(Handle, Rig.ASC->AbilityActorInfo.Get()); };

	TestFalse(TEXT("no weapon: no skill"), Skill->HasRequiredEquipment(*Rig.Hero));
	Rig.Equipment()->Equip(MakeSkillItem(TEXT("DA_Item_Sword")));
	TestFalse(TEXT("weapon put away: no skill"), CanUse());
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
	TestTrue(TEXT("sword without a shield: weapon skill"), CanUse());
	TestFalse(TEXT("and not the shield charge"), Charge->HasRequiredEquipment(*Rig.Hero));

	Rig.Combat()->CurrentEquippedWeaponTag = FGameplayTag();
	Rig.Equipment()->Equip(MakeSkillItem(TEXT("DA_Item_Shield_Test")));
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
	TestFalse(TEXT("with a shield: no weapon skill"), CanUse());
	TestTrue(TEXT("but the shield charge"), Charge->HasRequiredEquipment(*Rig.Hero));

	Rig.Combat()->CurrentEquippedWeaponTag = FGameplayTag();
	Rig.Equipment()->Equip(MakeSkillItem(TEXT("DA_Item_Greatsword")));
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
	TestTrue(TEXT("great weapons never carry a shield"), CanUse());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorWeaponSkillLinkTest, "DungeonCrawler.Skill.WeaponSkillDoesNotCutAttackWithoutMana",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorWeaponSkillLinkTest::RunTest(const FString& Parameters)
{
	const FSkillRig Rig;
	UWarriorAbilitySystemComponent* ASC = CastChecked<UWarriorAbilitySystemComponent>(Rig.ASC);
	Rig.Equipment()->Equip(MakeSkillItem(TEXT("DA_Item_Sword")));
	Rig.Combat()->CurrentEquippedWeaponTag = WarriorGameplayTags::Player_Weapon_Axe;
	const FGameplayAbilitySpecHandle Attack = ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestLightAttackAbility::StaticClass()));
	FGameplayAbilitySpec Spec(UHeroGameplayAbility_WeaponSkill::StaticClass());
	Spec.GetDynamicSpecSourceTags().AddTag(WarriorGameplayTags::InputTag_Skill_1);
	ASC->GiveAbility(Spec);
	const auto AttackActive = [&]() { return ASC->FindAbilitySpecFromHandle(Attack)->IsActive(); };

	Rig.SetMana(10.f);
	ASC->TryActivateAbility(Attack);
	ASC->OpenComboLink();
	ASC->OnAbilityInputPressed(WarriorGameplayTags::InputTag_Skill_1);
	TestTrue(TEXT("not enough mana: the attack goes on"), AttackActive());
	Rig.SetMana(100.f);
	ASC->OnAbilityInputPressed(WarriorGameplayTags::InputTag_Skill_1);
	TestFalse(TEXT("enough mana: the skill takes over at the link"), AttackActive());
	TestEqual(TEXT("mana paid"), ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute()), 70.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorShieldChargeContactTest, "DungeonCrawler.Skill.ShieldChargeHitsAtContact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorShieldChargeContactTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("in range but the shield has not reached it: wait"), UHeroGameplayAbility_ShieldCharge::ShouldHitNow(200.f, 95.f, false));
	TestTrue(TEXT("shield reached it: hit"), UHeroGameplayAbility_ShieldCharge::ShouldHitNow(90.f, 95.f, false));
	TestTrue(TEXT("charge ended: hit what is left in range"), UHeroGameplayAbility_ShieldCharge::ShouldHitNow(200.f, 95.f, true));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
