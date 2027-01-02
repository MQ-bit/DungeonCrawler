#include "AbilitySystem/Abilities/HeroGameplayAbility_OpenChest.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dungeon/WarriorTreasureChest.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Items/Weapons/WarriorWeaponBase.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "WarriorGameplayTags.h"

namespace
{
	/** 상자 앞자리로 끌어다 세우는 시간 */
	constexpr float AlignSeconds = 0.2f;
	constexpr float MoveCheckSeconds = 0.1f;
	constexpr float MoveTolerance = 25.f;
}

UHeroGameplayAbility_OpenChest::UHeroGameplayAbility_OpenChest()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_OpenChest));
	ActivationOwnedTags.AddTag(WarriorGameplayTags::Player_Status_OpeningChest);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_GuardBroken);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Rolling);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Blocking);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Charging);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Drinking);
	// Player.Ability 아래 전부. 여는 동안은 무방비여야 한다
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack.GetTag().RequestDirectParent());

	FAbilityTriggerData Trigger;
	Trigger.TriggerTag = WarriorGameplayTags::Player_Event_OpenChest;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(Trigger);
}

bool UHeroGameplayAbility_OpenChest::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const UWarriorAbilitySystemComponent* ASC = Cast<UWarriorAbilitySystemComponent>(ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr);
	return ASC && !ASC->IsAttacking() && Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UHeroGameplayAbility_OpenChest::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AWarriorTreasureChest* Target = TriggerEventData ? Cast<AWarriorTreasureChest>(const_cast<AActor*>(TriggerEventData->Target.Get())) : nullptr;
	AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	if (!Target || !Target->CanBeOpenedBy(*Hero) || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Chest = Target;
	Target->BeginOpening(OpenSeconds);

	Hero->GetCharacterMovement()->StopMovementImmediately();
	FVector Stand = Target->GetStandLocation();
	Stand.Z = Hero->GetActorLocation().Z;
	FLatentActionInfo Move;
	Move.CallbackTarget = this;
	UKismetSystemLibrary::MoveComponentTo(Hero->GetRootComponent(), Stand, (-Target->GetActorForwardVector()).Rotation(), true, true, AlignSeconds, true, EMoveComponentAction::Move, Move);
	GetWorld()->GetTimerManager().SetTimer(MoveCheckTimer, this, &ThisClass::CancelIfMoved, MoveCheckSeconds, true, AlignSeconds + MoveCheckSeconds);

	if (OpenMontage)
	{
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, OpenMontage)->ReadyForActivation();
		HiddenWeapon = GetHeroCombatComponentFromActorInfo()->GetCharacterCurrentEquippedWeapon();
		if (HiddenWeapon.IsValid())
		{
			HiddenWeapon->SetActorHiddenInGame(true);
		}
		// 웅크리면 팔에 찬 방패는 다리를 뚫고, 등에 멘 방패는 머리를 덮는다
		Hero->GetShieldMesh()->SetVisibility(false);
	}
	UAbilityTask_WaitGameplayEvent* WaitHit = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, WarriorGameplayTags::Shared_Event_HitReact, nullptr, true);
	WaitHit->EventReceived.AddDynamic(this, &ThisClass::OnHitWhileOpening);
	WaitHit->ReadyForActivation();

	UAbilityTask_WaitDelay* Open = UAbilityTask_WaitDelay::WaitDelay(this, OpenSeconds);
	Open->OnFinish.AddDynamic(this, &ThisClass::OnOpenFinished);
	Open->ReadyForActivation();
}

void UHeroGameplayAbility_OpenChest::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (Chest.IsValid())
	{
		Chest->CancelOpening();
	}
	Chest.Reset();
	if (HiddenWeapon.IsValid())
	{
		HiddenWeapon->SetActorHiddenInGame(false);
	}
	HiddenWeapon.Reset();
	if (AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo())
	{
		Hero->GetShieldMesh()->SetVisibility(true);
	}
	StandLocation.Reset();
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MoveCheckTimer);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UHeroGameplayAbility_OpenChest::OnOpenFinished()
{
	if (Chest.IsValid())
	{
		if (OpenSound)
		{
			UGameplayStatics::PlaySoundAtLocation(Chest.Get(), OpenSound, Chest->GetActorLocation());
		}
		Chest->FinishOpening();
	}
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UHeroGameplayAbility_OpenChest::OnHitWhileOpening(FGameplayEventData Payload)
{
	CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
}

void UHeroGameplayAbility_OpenChest::CancelIfMoved()
{
	const FVector Location = GetHeroCharacterFromActorInfo()->GetActorLocation();
	if (!StandLocation.IsSet())
	{
		StandLocation = Location;
	}
	else if (FVector::Dist2D(Location, *StandLocation) > MoveTolerance)
	{
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
	}
}
