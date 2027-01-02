#include "AbilitySystem/Abilities/HeroGameplayAbility_DrinkPotion.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Items/Weapons/WarriorWeaponBase.h"
#include "Kismet/GameplayStatics.h"
#include "WarriorGameplayTags.h"

UHeroGameplayAbility_DrinkPotion::UHeroGameplayAbility_DrinkPotion()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	ActivationOwnedTags.AddTag(WarriorGameplayTags::Player_Status_Drinking);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_GuardBroken);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Rolling);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Blocking);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Charging);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Drinking);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_OpeningChest);
	// 마시는 동안은 걷기만 된다
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack);
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Block);
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Roll);
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Skill_ShieldCharge);
	BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Skill_WarCry);
}

bool UHeroGameplayAbility_DrinkPotion::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
	return Hero && Hero->GetHeroInventoryComponent()->GetPotionCount(PotionType) > 0
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void UHeroGameplayAbility_DrinkPotion::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo) || !GetHeroCharacterFromActorInfo()->GetHeroInventoryComponent()->RemovePotion(PotionType))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	bHoldingPotion = true;
	if (DrinkMontage)
	{
		UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, DrinkMontage)->ReadyForActivation();
		HiddenWeapon = GetHeroCombatComponentFromActorInfo()->GetCharacterCurrentEquippedWeapon();
		if (HiddenWeapon.IsValid())
		{
			HiddenWeapon->SetActorHiddenInGame(true);
		}
	}
	if (BottleMesh)
	{
		AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
		Bottle = NewObject<UStaticMeshComponent>(Hero);
		Bottle->SetStaticMesh(BottleMesh);
		Bottle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bottle->SetupAttachment(Hero->GetMesh(), TEXT("hand_r"));
		Bottle->SetRelativeTransform(BottleTransform);
		Bottle->RegisterComponent();
	}
	UAbilityTask_WaitGameplayEvent* WaitHit = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, WarriorGameplayTags::Shared_Event_HitReact, nullptr, true);
	WaitHit->EventReceived.AddDynamic(this, &ThisClass::OnHitWhileDrinking);
	WaitHit->ReadyForActivation();

	UAbilityTask_WaitDelay* Drink = UAbilityTask_WaitDelay::WaitDelay(this, DrinkSeconds);
	Drink->OnFinish.AddDynamic(this, &ThisClass::OnDrinkFinished);
	Drink->ReadyForActivation();
}

void UHeroGameplayAbility_DrinkPotion::OnDrinkFinished()
{
	AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	bHoldingPotion = false;
	if (PotionEffect)
	{
		BP_ApplyGameplayEffectToOwner(PotionEffect);
		if (DrinkSound)
		{
			UGameplayStatics::PlaySoundAtLocation(Hero, DrinkSound, Hero->GetActorLocation());
		}
	}
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UHeroGameplayAbility_DrinkPotion::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (bHoldingPotion)
	{
		bHoldingPotion = false;
		if (AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo())
		{
			Hero->GetHeroInventoryComponent()->AddPotion(PotionType);
		}
	}
	if (HiddenWeapon.IsValid())
	{
		HiddenWeapon->SetActorHiddenInGame(false);
	}
	HiddenWeapon.Reset();
	if (Bottle)
	{
		Bottle->DestroyComponent();
		Bottle = nullptr;
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UHeroGameplayAbility_DrinkPotion::OnHitWhileDrinking(FGameplayEventData Payload)
{
	CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
}
