#include "AbilitySystem/Abilities/HeroGameplayAbility_ShieldCharge.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "EngineUtils.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"
#include "WarriorFunctionLibrary.h"
#include "WarriorGameplayTags.h"

namespace
{
	constexpr float ChargeFlinchSeconds = 1.f;
	constexpr float SweepInterval = 0.05f;
}

UHeroGameplayAbility_ShieldCharge::UHeroGameplayAbility_ShieldCharge()
{
	ManaCost = 30.f;
	CooldownSeconds = 10.f;
	CooldownTag = WarriorGameplayTags::Player_Cooldown_Skill_ShieldCharge;
	SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Skill_ShieldCharge));
	ActivationOwnedTags.AddTag(WarriorGameplayTags::Player_Status_Charging);
}

bool UHeroGameplayAbility_ShieldCharge::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	// 무기를 넣은 동안 방패는 등에 있어 방패로 돌진할 수 없다
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(ActorInfo->AvatarActor.Get());
	return Hero && Hero->GetHeroCombatComponent()->CurrentEquippedWeaponTag.IsValid()
		&& Hero->GetHeroEquipmentComponent()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield);
}

void UHeroGameplayAbility_ShieldCharge::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitSkill())
	{
		return;
	}
	HitActors.Reset();
	const AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	if (SkillMontage)
	{
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, SkillMontage)->ReadyForActivation();
	}
	UAbilityTask_ApplyRootMotionConstantForce* Charge = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
		this, NAME_None, Hero->GetActorForwardVector(), ChargeDistance / ChargeSeconds, ChargeSeconds, false, nullptr,
		ERootMotionFinishVelocityMode::SetVelocity, FVector::ZeroVector, 0.f, true);
	Charge->OnFinish.AddDynamic(this, &ThisClass::OnChargeFinished);
	Charge->ReadyForActivation();
	GetWorld()->GetTimerManager().SetTimer(SweepTimer, FTimerDelegate::CreateUObject(this, &ThisClass::SweepForTargets), SweepInterval, true, 0.f);
}

void UHeroGameplayAbility_ShieldCharge::SweepForTargets()
{
	AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	const FVector Center = Hero->GetActorLocation() + Hero->GetActorForwardVector() * HitReach;
	for (TActorIterator<AWarriorEnemyCharacter> It(GetWorld()); It; ++It)
	{
		AWarriorEnemyCharacter* Enemy = *It;
		UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();
		if (HitActors.Contains(Enemy) || !EnemyASC || EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead)
			|| FVector::Dist2D(Enemy->GetActorLocation(), Center) > HitRadius)
		{
			continue;
		}
		HitActors.Add(Enemy);

		if (DamageEffectClass)
		{
			const UHeroCombatComponent* Combat = Hero->GetHeroCombatComponent();
			const AWarriorHeroWeapon* Weapon = Combat->GetHeroCurrentEquippedWeapon();
			if (!Weapon)
			{
				Weapon = Cast<AWarriorHeroWeapon>(Combat->GetCharacterCarriedWeaponByTag(WarriorGameplayTags::Player_Weapon_Axe));
			}
			const float WeaponDamage = Weapon ? Weapon->ItemBaseDamage : 0.f;
			NativeApplyEffectSpecHandleToTarget(Enemy, MakeHeroDamageEffectSpecHandle(DamageEffectClass, WeaponDamage * DamageScale,
				WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy, 1));
		}
		// 살짝 띄워야 바닥 마찰에 바로 멈추지 않고 밀려난다
		Enemy->LaunchCharacter(Hero->GetActorForwardVector() * KnockbackSpeed + FVector(0.f, 0.f, KnockbackSpeed * 0.25f), true, true);
		UWarriorFunctionLibrary::ApplyTimedStatus(*EnemyASC, WarriorGameplayTags::Enemy_Status_Staggered, ChargeFlinchSeconds);

		FGameplayEventData Data;
		Data.Instigator = Hero;
		Data.Target = Enemy;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Enemy, WarriorGameplayTags::Shared_Event_HitReact, Data);
	}
}

void UHeroGameplayAbility_ShieldCharge::OnChargeFinished()
{
	const AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	if (SkillEffect && Hero)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(Hero, SkillEffect, Hero->GetActorLocation() + Hero->GetActorForwardVector() * HitReach);
	}
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UHeroGameplayAbility_ShieldCharge::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	GetWorld()->GetTimerManager().ClearTimer(SweepTimer);
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
