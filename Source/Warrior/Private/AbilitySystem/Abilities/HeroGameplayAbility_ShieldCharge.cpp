#include "AbilitySystem/Abilities/HeroGameplayAbility_ShieldCharge.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Curves/CurveFloat.h"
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
	// 당긴 방패가 몸 앞으로 나올 때까지. 코앞의 적도 방패가 나온 뒤에 맞는다
	constexpr float ShieldUpSeconds = 0.07f;
	// 방패가 몸 앞으로 나와 있는 거리
	constexpr float ShieldAhead = 25.f;

	// 돌진 속도 곡선(진행 0~1, 속도 배율): 가속해서 달리다가 끝에서 제동한다
	constexpr float ChargeSpeedKeys[][2] = { { 0.f, 0.4f }, { 0.25f, 1.3f }, { 0.75f, 1.3f }, { 1.f, 0.3f } };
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
	return Hero && Hero->GetHeroCombatComponent()->CurrentEquippedWeaponTag.IsValid() && HasRequiredEquipment(*Hero);
}

bool UHeroGameplayAbility_ShieldCharge::HasRequiredEquipment(const AWarriorHeroCharacter& Hero) const
{
	return Hero.GetHeroEquipmentComponent()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield) != nullptr;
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
	if (WindupSeconds > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(PhaseTimer, FTimerDelegate::CreateUObject(this, &ThisClass::StartCharge), WindupSeconds, false);
	}
	else
	{
		StartCharge();
	}
}

void UHeroGameplayAbility_ShieldCharge::StartCharge()
{
	if (!ChargeSpeedCurve)
	{
		ChargeSpeedCurve = NewObject<UCurveFloat>(this);
		for (const auto& Key : ChargeSpeedKeys)
		{
			ChargeSpeedCurve->FloatCurve.AddKey(Key[0], Key[1]);
		}
	}
	// 곡선을 곱해도 ChargeDistance만큼 가도록 곡선의 평균으로 나눈다
	float CurveAverage = 0.f;
	for (int32 i = 1; i < UE_ARRAY_COUNT(ChargeSpeedKeys); ++i)
	{
		CurveAverage += (ChargeSpeedKeys[i][0] - ChargeSpeedKeys[i - 1][0]) * (ChargeSpeedKeys[i][1] + ChargeSpeedKeys[i - 1][1]) * 0.5f;
	}

	const AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	UAbilityTask_ApplyRootMotionConstantForce* Charge = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
		this, NAME_None, Hero->GetActorForwardVector(), ChargeDistance / ChargeSeconds / CurveAverage, ChargeSeconds, false, ChargeSpeedCurve,
		ERootMotionFinishVelocityMode::SetVelocity, FVector::ZeroVector, 0.f, true);
	Charge->OnFinish.AddDynamic(this, &ThisClass::OnChargeFinished);
	Charge->ReadyForActivation();
	GetWorld()->GetTimerManager().SetTimer(SweepTimer, FTimerDelegate::CreateUObject(this, &ThisClass::SweepForTargets, false), SweepInterval, true, ShieldUpSeconds);
}

bool UHeroGameplayAbility_ShieldCharge::ShouldHitNow(float ForwardDistance, float ContactDistance, bool bChargeEnded)
{
	return bChargeEnded || ForwardDistance <= ContactDistance;
}

void UHeroGameplayAbility_ShieldCharge::SweepForTargets(bool bChargeEnded)
{
	AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	const FVector Forward = Hero->GetActorForwardVector();
	const FVector Center = Hero->GetActorLocation() + Forward * HitReach;
	bool bHitAny = false;
	for (TActorIterator<AWarriorEnemyCharacter> It(GetWorld()); It; ++It)
	{
		AWarriorEnemyCharacter* Enemy = *It;
		UAbilitySystemComponent* EnemyASC = Enemy->GetAbilitySystemComponent();
		if (HitActors.Contains(Enemy) || !EnemyASC || EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead)
			|| FVector::Dist2D(Enemy->GetActorLocation(), Center) > HitRadius)
		{
			continue;
		}
		const float ContactDistance = Hero->GetSimpleCollisionRadius() + Enemy->GetSimpleCollisionRadius() + ShieldAhead;
		if (!ShouldHitNow(FVector::DotProduct(Enemy->GetActorLocation() - Hero->GetActorLocation(), Forward), ContactDistance, bChargeEnded))
		{
			continue;
		}
		HitActors.Add(Enemy);
		bHitAny = true;
		FVector Contact = Enemy->GetActorLocation() - Forward * Enemy->GetSimpleCollisionRadius();
		Contact.Z = Hero->GetShieldMesh()->Bounds.Origin.Z;
		if (SkillEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(Hero, SkillEffect, Contact);
		}
		Hero->GetHeroCombatComponent()->PlayShieldHit(*Enemy, Contact, true);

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
		// 피격 반응 능력이 먼저 켜지므로 그 뒤에 재생해야 덮인다
		Enemy->PlayKnockedBack();
	}
	if (bHitAny)
	{
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Hero, WarriorGameplayTags::Player_Event_HitPause, FGameplayEventData());
		Hero->GetHeroCombatComponent()->StartHitStop(Hero->GetHeroCombatComponent()->HeavyHitStopSeconds);
	}
}

void UHeroGameplayAbility_ShieldCharge::OnChargeFinished()
{
	GetWorld()->GetTimerManager().ClearTimer(SweepTimer);
	SweepForTargets(true);
	if (RecoverSeconds > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(PhaseTimer, FTimerDelegate::CreateUObject(this, &ThisClass::FinishSkill), RecoverSeconds, false);
	}
	else
	{
		FinishSkill();
	}
}

void UHeroGameplayAbility_ShieldCharge::FinishSkill()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UHeroGameplayAbility_ShieldCharge::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	GetWorld()->GetTimerManager().ClearTimer(SweepTimer);
	GetWorld()->GetTimerManager().ClearTimer(PhaseTimer);
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
