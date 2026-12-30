#include "AbilitySystem/Abilities/HeroGameplayAbility_Execute.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "WarriorGameplayTags.h"

UHeroGameplayAbility_Execute::UHeroGameplayAbility_Execute()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Execute));
	ActivationOwnedTags.AddTag(WarriorGameplayTags::Shared_Status_Invincible);
	CancelAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack);
	// Player.Ability 아래 전부. 처형 모션 중에는 공격도 구르기도 막기도 끼어들지 못한다.
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack.GetTag().RequestDirectParent());
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Shared_Ability_HitReact);

	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = WarriorGameplayTags::Player_Event_Execute;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);
}

void UHeroGameplayAbility_Execute::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AWarriorEnemyCharacter* Enemy = TriggerEventData ? Cast<AWarriorEnemyCharacter>(const_cast<AActor*>(TriggerEventData->Target.Get())) : nullptr;
	AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	const bool bBothHands = GetHeroCombatComponentFromActorInfo()->UsesBothHandsExecution();
	if (!Enemy || !Enemy->CanBeExecuted(bBothHands) || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const AWarriorHeroWeapon* DrawnWeapon = GetHeroCombatComponentFromActorInfo()->GetHeroCurrentEquippedWeapon();
	const FWarriorHeroWeaponData WeaponData = DrawnWeapon ? DrawnWeapon->HeroWeaponData : FWarriorHeroWeaponData();
	FVector ToEnemy = (Enemy->GetActorLocation() - Hero->GetActorLocation()).GetSafeNormal2D();
	if (ToEnemy.IsNearlyZero())
	{
		ToEnemy = Hero->GetActorForwardVector();
	}
	Hero->SetActorRotation(ToEnemy.Rotation());
	FVector EnemySpot = Hero->GetActorLocation() + ToEnemy * (WeaponData.ExecutePairDistance > 0.f ? WeaponData.ExecutePairDistance : PairDistance)
		+ FVector::CrossProduct(FVector::UpVector, ToEnemy) * WeaponData.ExecutePairSideOffset;
	EnemySpot.Z = Enemy->GetActorLocation().Z;
	Enemy->SetActorLocationAndRotation(EnemySpot, (-ToEnemy).Rotation(), true);

	Enemy->ReceiveExecution([this, Enemy, DrawnWeapon]()
	{
		if (!DamageEffectClass)
		{
			return;
		}
		NativeApplyEffectSpecHandleToTarget(Enemy, MakeHeroDamageEffectSpecHandle(DamageEffectClass, (DrawnWeapon ? DrawnWeapon->ItemBaseDamage : 0.f) * DamageScale, FGameplayTag(), 0));
	}, bBothHands);

	UAnimMontage* Montage = WeaponData.ExecuteMontage ? WeaponData.ExecuteMontage.Get() : ExecuteMontage.Get();
	if (!Montage)
	{
		OnMontageEnded();
		return;
	}
	UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Montage);
	Task->OnCompleted.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnCancelled.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->ReadyForActivation();
}

void UHeroGameplayAbility_Execute::OnMontageEnded()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
