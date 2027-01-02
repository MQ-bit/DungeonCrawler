// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimInstances/Hero/WarriorHeroLinkedAnimLayer.h"
#include "AnimInstances/Hero/WarriorHeroAnimInstance.h"
#include "WarriorGameplayTags.h"

UWarriorHeroAnimInstance* UWarriorHeroLinkedAnimLayer::GetHeroAnimInstance() const
{
    return Cast<UWarriorHeroAnimInstance>(GetOwningComponent()->GetAnimInstance());
}

bool UWarriorHeroLinkedAnimLayer::IsStrafing() const
{
	return DoesOwnerHaveTag(WarriorGameplayTags::Player_Status_TargetLock) || DoesOwnerHaveTag(WarriorGameplayTags::Player_Status_Blocking);
}
