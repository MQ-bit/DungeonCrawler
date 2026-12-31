// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimNotifies/WarriorAnimNotifies.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_ComboLink::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (UWarriorAbilitySystemComponent* ASC = Cast<UWarriorAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(MeshComp->GetOwner())))
	{
		ASC->OpenComboLink();
	}
}

void UAnimNotify_HitStop::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(MeshComp->GetOwner()))
	{
		Hero->GetHeroCombatComponent()->StartHitStop(Seconds);
	}
}

void UAnimNotifyState_ShieldPlacement::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(MeshComp->GetOwner()))
	{
		Hero->SetShieldOnBack(bOnBack);
	}
}

void UAnimNotifyState_ShieldPlacement::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(MeshComp->GetOwner()))
	{
		Hero->SetShieldOnBack(!Hero->GetHeroCombatComponent()->CurrentEquippedWeaponTag.IsValid());
	}
}
