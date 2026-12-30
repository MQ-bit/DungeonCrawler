// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/Combat/HeroCombatComponent.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "Animation/AnimMontage.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "WarriorGameplayTags.h"

#include "WarriorDebugHelper.h"

AWarriorHeroWeapon* UHeroCombatComponent::GetHeroCarriedWeaponByTag(FGameplayTag InWeaponTag) const
{
    return Cast<AWarriorHeroWeapon>(GetCharacterCarriedWeaponByTag(InWeaponTag));
}

AWarriorHeroWeapon* UHeroCombatComponent::GetHeroCurrentEquippedWeapon() const
{
	return Cast<AWarriorHeroWeapon>(GetCharacterCurrentEquippedWeapon());
}

float UHeroCombatComponent::GetHeroCurrentEquippWeaponDamageAtLevel(float InLevel) const
{
	// 데미지는 무기 아이템이 정한다. InLevel은 블루프린트가 이 시그니처로 부르고 있어서 남겨 둔다.
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	return Weapon ? Weapon->ItemBaseDamage : 0.f;
}

UAnimMontage* UHeroCombatComponent::GetGuardMontageOr(UAnimMontage* Fallback) const
{
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	return Weapon && Weapon->HeroWeaponData.GuardMontage ? Weapon->HeroWeaponData.GuardMontage.Get() : Fallback;
}

void UHeroCombatComponent::OnHitTargetActor(AActor* HitActor)
{
	if (OverlappedActors.Contains(HitActor))
	{
		return;
	}

	OverlappedActors.AddUnique(HitActor);

	FGameplayEventData Data;
	Data.Instigator = GetOwningPawn();
	Data.Target = HitActor;

	// 그로기에 빠진 적은 맞는 대신 처형된다. 처형 능력이 없거나 켜지지 못하면 평소처럼 맞는다.
	const AWarriorEnemyCharacter* Enemy = Cast<AWarriorEnemyCharacter>(HitActor);
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(GetOwningPawn());
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwningPawn());
	if (Enemy && Enemy->CanBeExecuted(Hero && Hero->GetHeroEquipmentComponent()->IsHoldingBothHandsWeapon()) && ASC && ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Execute, &Data) > 0)
	{
		return;
	}

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		GetOwningPawn(),
		WarriorGameplayTags::Shared_Event_MeleeHit,
		Data
	);
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		GetOwningPawn(),
		WarriorGameplayTags::Player_Event_HitPause,
		FGameplayEventData()
	);
}




void UHeroCombatComponent::OnWeaponPulledFromTargetActor(AActor* InteractedActor)
{
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		GetOwningPawn(),
		WarriorGameplayTags::Player_Event_HitPause,
		FGameplayEventData()
	);
}
