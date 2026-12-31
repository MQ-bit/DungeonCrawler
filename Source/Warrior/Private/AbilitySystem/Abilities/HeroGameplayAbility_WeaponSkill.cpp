#include "AbilitySystem/Abilities/HeroGameplayAbility_WeaponSkill.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "WarriorGameplayTags.h"

UHeroGameplayAbility_WeaponSkill::UHeroGameplayAbility_WeaponSkill()
{
	ManaCost = 30.f;
	CooldownSeconds = 10.f;
	// Q 한 칸을 방패 돌진과 나눠 쓴다. 따로 두면 방패를 벗었다 껴서 두 기술을 연달아 쓸 수 있다
	CooldownTag = WarriorGameplayTags::Player_Cooldown_Skill_ShieldCharge;
	SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Attack_Skill));
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Equip_Axe);
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Unequip_Axe);
}

bool UHeroGameplayAbility_WeaponSkill::HasRequiredEquipment(const AWarriorHeroCharacter& Hero) const
{
	const AWarriorHeroWeapon* Weapon = Hero.GetHeroCombatComponent()->GetHeroCarriedWeaponByTag(WarriorGameplayTags::Player_Weapon_Axe);
	return Weapon && Weapon->HeroWeaponData.SkillMontage;
}

bool UHeroGameplayAbility_WeaponSkill::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(ActorInfo->AvatarActor.Get());
	return Hero && Hero->GetHeroCombatComponent()->GetHeroCurrentEquippedWeapon() && HasRequiredEquipment(*Hero);
}

void UHeroGameplayAbility_WeaponSkill::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitSkill())
	{
		return;
	}
	SkillMontage = GetHeroCombatComponentFromActorInfo()->GetHeroCurrentEquippedWeapon()->HeroWeaponData.SkillMontage;
	UAbilityTask_WaitGameplayEvent* WaitHit = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, WarriorGameplayTags::Shared_Event_MeleeHit);
	WaitHit->EventReceived.AddDynamic(this, &ThisClass::OnMeleeHit);
	WaitHit->ReadyForActivation();
	PlayMontageThenEnd();
}

void UHeroGameplayAbility_WeaponSkill::OnMeleeHit(FGameplayEventData Payload)
{
	UHeroCombatComponent* Combat = GetHeroCombatComponentFromActorInfo();
	const AWarriorHeroWeapon* Weapon = Combat->GetHeroCurrentEquippedWeapon();
	AActor* Target = const_cast<AActor*>(Payload.Target.Get());
	if (!Weapon || !Target || !DamageEffectClass)
	{
		return;
	}
	if (WeaponHitSoundGameplayCueTag.IsValid())
	{
		K2_ExecuteGameplayCue(WeaponHitSoundGameplayCueTag, FGameplayEffectContextHandle());
	}
	const FGameplayTag AttackType = Weapon->HeroWeaponData.bSkillIsFlurry ? WarriorGameplayTags::Player_SetByCaller_AttackType_Light : WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy;
	const FActiveGameplayEffectHandle Applied = NativeApplyEffectSpecHandleToTarget(Target, MakeHeroDamageEffectSpecHandle(DamageEffectClass,
		Combat->GetHeroCurrentEquippWeaponDamageAtLevel(GetAbilityLevel()) * Weapon->HeroWeaponData.SkillDamageScale, AttackType, 1));
	if (Applied.WasSuccessfullyApplied())
	{
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Target, WarriorGameplayTags::Shared_Event_HitReact, Payload);
	}
}
