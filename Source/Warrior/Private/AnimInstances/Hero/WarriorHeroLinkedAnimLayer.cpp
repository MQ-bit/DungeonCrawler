// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimInstances/Hero/WarriorHeroLinkedAnimLayer.h"
#include "AnimInstances/Hero/WarriorHeroAnimInstance.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Stamina/HeroStaminaComponent.h"
#include "WarriorGameplayTags.h"

UWarriorHeroAnimInstance* UWarriorHeroLinkedAnimLayer::GetHeroAnimInstance() const
{
    return Cast<UWarriorHeroAnimInstance>(GetOwningComponent()->GetAnimInstance());
}

bool UWarriorHeroLinkedAnimLayer::IsStrafing() const
{
	if (DoesOwnerHaveTag(WarriorGameplayTags::Player_Status_Blocking))
	{
		return true;
	}
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(TryGetPawnOwner());
	return Hero && DoesOwnerHaveTag(WarriorGameplayTags::Player_Status_TargetLock) && !Hero->GetHeroStaminaComponent()->WasSprinting();
}
