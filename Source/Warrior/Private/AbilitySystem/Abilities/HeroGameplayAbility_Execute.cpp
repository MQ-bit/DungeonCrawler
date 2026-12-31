#include "AbilitySystem/Abilities/HeroGameplayAbility_Execute.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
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
	TArray<FWarriorExecution> Choices = Enemy ? GetHeroCombatComponentFromActorInfo()->FindExecutions(*Enemy) : TArray<FWarriorExecution>();
	if (Choices.IsEmpty() || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (Choices.Num() > 1)
	{
		const int32 Last = Choices.IndexOfByPredicate([this](const FWarriorExecution& Choice) { return Choice.Motion == LastMotion; });
		if (Last != INDEX_NONE)
		{
			Choices.RemoveAt(Last);
		}
	}
	const FWarriorExecution Execution = Choices[FMath::RandHelper(Choices.Num())];
	LastMotion = Execution.Motion;

	// 당기고 밀치는 모션은 두 사람이 겹치거나 지나쳐 간다. 캡슐끼리 막으면 짝이 어긋난다.
	Victim = Enemy;
	Hero->MoveIgnoreActorAdd(Enemy);
	Enemy->MoveIgnoreActorAdd(Hero);

	FVector ToEnemy = (Enemy->GetActorLocation() - Hero->GetActorLocation()).GetSafeNormal2D();
	if (ToEnemy.IsNearlyZero())
	{
		ToEnemy = Hero->GetActorForwardVector();
	}
	Hero->SetActorRotation(ToEnemy.Rotation());
	FVector EnemySpot = Hero->GetActorLocation() + ToEnemy * Execution.PairDistance
		+ FVector::CrossProduct(FVector::UpVector, ToEnemy) * Execution.PairSideOffset;
	EnemySpot.Z = Enemy->GetActorLocation().Z;
	Enemy->SetActorLocationAndRotation(EnemySpot, (-ToEnemy).Rotation(), true);
	// 적이 벽에 막혀 자리까지 못 가면 주인공이 그만큼 물러난다
	Hero->SetActorLocation(Hero->GetActorLocation() + Enemy->GetActorLocation() - EnemySpot, true);

	Enemy->ReceiveExecution(Execution.Motion, [this, Enemy]()
	{
		if (!DamageEffectClass)
		{
			return;
		}
		NativeApplyEffectSpecHandleToTarget(Enemy, MakeHeroDamageEffectSpecHandle(DamageEffectClass, GetHeroCombatComponentFromActorInfo()->GetHeroCurrentEquippedWeapon()->ItemBaseDamage * DamageScale, FGameplayTag(), 0));
	});

	if (!Execution.Montage)
	{
		OnMontageEnded();
		return;
	}
	UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, Execution.Montage);
	Task->OnCompleted.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnCancelled.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->ReadyForActivation();
}

void UHeroGameplayAbility_Execute::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	if (Victim.IsValid() && Hero)
	{
		Hero->MoveIgnoreActorRemove(Victim.Get());
		Victim->MoveIgnoreActorRemove(Hero);
	}
	Victim.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UHeroGameplayAbility_Execute::OnMontageEnded()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
