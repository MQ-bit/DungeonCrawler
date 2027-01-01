#include "Components/Combat/EnemyCombatComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "WarriorGameplayTags.h"
#include "WarriorFunctionLibrary.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CharacterFeedbackComponent.h"

#include "WarriorDebugHelper.h"

void UEnemyCombatComponent::OnHitTargetActor(AActor* HitActor)
{
	if (OverlappedActors.Contains(HitActor) || UWarriorFunctionLibrary::NativeDoesActorHaveTag(HitActor, WarriorGameplayTags::Shared_Status_Invincible))
	{
		return;
	}

	OverlappedActors.AddUnique(HitActor);

	bool bIsValidBlock = false;

	const bool bIsPlayerBlocking = UWarriorFunctionLibrary::NativeDoesActorHaveTag(HitActor,WarriorGameplayTags::Player_Status_Blocking);
	// 방패 돌진 중에는 정면 공격을 비용 없이 막는다
	const bool bIsPlayerCharging = UWarriorFunctionLibrary::NativeDoesActorHaveTag(HitActor, WarriorGameplayTags::Player_Status_Charging);
	const bool bIsMyAttackUnblockable = UWarriorFunctionLibrary::NativeDoesActorHaveTag(GetOwningPawn(),WarriorGameplayTags::Enemy_Status_Unbloackable);

	if ((bIsPlayerBlocking || bIsPlayerCharging) && !bIsMyAttackUnblockable)
	{
		bIsValidBlock = UWarriorFunctionLibrary::IsValidBlock(GetOwningPawn(),HitActor);
	}

	FGameplayEventData EventData;
	EventData.Instigator = GetOwningPawn();
	EventData.Target = HitActor;

	if (bIsValidBlock)
	{
		AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(HitActor);
		if (Hero && bIsPlayerBlocking)
		{
			const AWarriorEnemyCharacter* Enemy = Cast<AWarriorEnemyCharacter>(GetOwningPawn());
			// 튕겨 나는 적은 남은 휘두름이 끊기므로, 막는 비용이 줄지 않게 공격 전체의 몫을 한 번에 받는다
			const float SwingShare = Enemy && !Enemy->RecoilsWhenBlocked() ? Enemy->GetSwingDamageShare() : 1.f;
			Hero->ReceiveBlockedAttack(GetOwningPawn(), Enemy ? Enemy->GetBlockStaminaDamage() * SwingShare : 20.f);
		}
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
			HitActor,
			WarriorGameplayTags::Player_Event_SuccessfulBlock,
			EventData
		);
	}
	else
	{
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
			GetOwningPawn(),
			WarriorGameplayTags::Shared_Event_MeleeHit,
			EventData
		);
		const AWarriorEnemyCharacter* Enemy = Cast<AWarriorEnemyCharacter>(GetOwningPawn());
		const AWarriorBaseCharacter* Victim = Cast<AWarriorBaseCharacter>(HitActor);
		if (Enemy && Victim)
		{
			const UBoxComponent* Box = Enemy->GetRightHandCollisionBox()->IsQueryCollisionEnabled() ? Enemy->GetRightHandCollisionBox() : Enemy->GetLeftHandCollisionBox();
			Victim->GetFeedbackComponent()->PlayHit(ClosestPointInBox(*Box, Victim->GetActorLocation()), false);
		}
	}
}

void UEnemyCombatComponent::ToggleBodyCollsionBoxCollision(bool bShouldEnable, EToggleDamageType ToggleDamageType)
{
	AWarriorEnemyCharacter* OwningEnemyCharacter = GetOwningPawn<AWarriorEnemyCharacter>();

	check(OwningEnemyCharacter);

	UBoxComponent* LeftHandCollisionBox = OwningEnemyCharacter->GetLeftHandCollisionBox();
	UBoxComponent* RightHandCollisionBox = OwningEnemyCharacter->GetRightHandCollisionBox();

	check(LeftHandCollisionBox && RightHandCollisionBox);

	switch (ToggleDamageType)
	{
	case EToggleDamageType::LeftHand:
		LeftHandCollisionBox->SetCollisionEnabled(bShouldEnable? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		break;

	case EToggleDamageType::RightHand:
		RightHandCollisionBox->SetCollisionEnabled(bShouldEnable? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		break;

	default:
		break;
	}

	if (!bShouldEnable)
	{
		OverlappedActors.Empty();
	}
	else
	{
		OwningEnemyCharacter->SetActorTickEnabled(true);
		OwningEnemyCharacter->GetFeedbackComponent()->PlaySwing();
	}
}
