// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/Combat/HeroCombatComponent.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CharacterFeedbackComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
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
	return Weapon ? Weapon->ItemBaseDamage * Weapon->HeroWeaponData.DamageScale : 0.f;
}

UAnimMontage* UHeroCombatComponent::GetGuardMontageOr(UAnimMontage* Fallback) const
{
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	return Weapon && Weapon->HeroWeaponData.GuardMontage ? Weapon->HeroWeaponData.GuardMontage.Get() : Fallback;
}

UAnimMontage* UHeroCombatComponent::GetRollMontageOr(UAnimMontage* Fallback, UAnimMontage* LightFallback, UAnimMontage* HeavyFallback) const
{
	if (UAnimMontage* Backstep = GetBackstepMontage())
	{
		return Backstep;
	}
	const auto Pick = [Tier = GetEquipLoad()](UAnimMontage* Medium, UAnimMontage* Light, UAnimMontage* Heavy)
	{
		UAnimMontage* Montage = Tier == EWarriorEquipLoad::Light ? Light : Tier == EWarriorEquipLoad::Heavy ? Heavy : Medium;
		return Montage ? Montage : Medium;
	};
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	UAnimMontage* WeaponRoll = Weapon ? Pick(Weapon->HeroWeaponData.RollMontage, Weapon->HeroWeaponData.LightRollMontage, Weapon->HeroWeaponData.HeavyRollMontage) : nullptr;
	return WeaponRoll ? WeaponRoll : Pick(Fallback, LightFallback, HeavyFallback);
}

float UHeroCombatComponent::GetRollDistance() const
{
	return IsBackstep() ? WarriorEquipLoad::GetBackstepDistance(GetEquipLoad()) : WarriorEquipLoad::GetRollDistance(GetEquipLoad());
}

UAnimMontage* UHeroCombatComponent::GetBackstepMontage() const
{
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(GetOwningPawn());
	if (!Hero || Hero->IsHoldingMoveKey())
	{
		return nullptr;
	}
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	return Weapon && Weapon->HeroWeaponData.BackstepMontage ? Weapon->HeroWeaponData.BackstepMontage : BackstepMontage;
}

void UHeroCombatComponent::ToggleWeaponCollision(bool bShouldEnable, EToggleDamageType ToggleDamageType)
{
	Super::ToggleWeaponCollision(bShouldEnable, ToggleDamageType);

	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(GetOwningPawn());
	if (!bShouldEnable && Hero)
	{
		Hero->GetWarriorAbilitySystemComponent()->OpenRecoveryCancel();
	}
}

EWarriorEquipLoad UHeroCombatComponent::GetEquipLoad() const
{
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(GetOwningPawn());
	return WarriorEquipLoad::GetTier(Hero ? Hero->GetHeroInventoryComponent()->GetCarriedWeight() : 0.f);
}

UAnimMontage* UHeroCombatComponent::GetMoveAttackMontageOr(UAnimMontage* Fallback) const
{
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	const UWarriorAbilitySystemComponent* ASC = Cast<UWarriorAbilitySystemComponent>(UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwningPawn()));
	const EWarriorMoveAttack Move = Weapon && ASC ? ASC->GetMoveAttack() : EWarriorMoveAttack::None;
	UAnimMontage* Montage = Move == EWarriorMoveAttack::Sprint ? Weapon->HeroWeaponData.SprintAttackMontage.Get()
		: Move == EWarriorMoveAttack::Roll ? Weapon->HeroWeaponData.RollAttackMontage.Get() : nullptr;
	return Montage ? Montage : Fallback;
}

TArray<FWarriorExecution> UHeroCombatComponent::FindExecutions(const AWarriorEnemyCharacter& Enemy) const
{
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	return Weapon ? Weapon->HeroWeaponData.Executions.FilterByPredicate([&Enemy](const FWarriorExecution& Execution) { return Enemy.CanBeExecuted(Execution.Motion); })
		: TArray<FWarriorExecution>();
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
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwningPawn());
	if (Enemy && !FindExecutions(*Enemy).IsEmpty() && ASC && ASC->HandleGameplayEvent(WarriorGameplayTags::Player_Event_Execute, &Data) > 0)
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

	FGameplayTagContainer HeavyTags(WarriorGameplayTags::Player_Ability_Attack_Heavy);
	const AWarriorHeroWeapon* Weapon = GetHeroCurrentEquippedWeapon();
	if (Weapon && !Weapon->HeroWeaponData.bSkillIsFlurry)
	{
		HeavyTags.AddTag(WarriorGameplayTags::Player_Ability_Attack_Skill);
	}
	const bool bHeavy = ASC && ASC->GetActivatableAbilities().ContainsByPredicate([&HeavyTags](const FGameplayAbilitySpec& Spec)
	{
		return Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasAny(HeavyTags);
	});
	StartHitStop(bHeavy ? HeavyHitStopSeconds : LightHitStopSeconds);
	if (Enemy && IsStrikingWithShield())
	{
		PlayShieldHit(*Enemy, GetHitPoint(*Enemy), bHeavy);
	}
	else if (Enemy && Weapon)
	{
		Enemy->GetFeedbackComponent()->PlayHit(GetHitPoint(*Enemy), bHeavy, Weapon->HeroWeaponData.HitSound, Weapon->HeroWeaponData.HitSoundPitch);
	}
}

bool UHeroCombatComponent::IsStrikingWithShield() const
{
	return GetOwningPawn<AWarriorHeroCharacter>()->GetShieldCollisionBox()->IsQueryCollisionEnabled();
}

FVector UHeroCombatComponent::GetHitPoint(const AActor& Target) const
{
	const UBoxComponent* Box = IsStrikingWithShield() ? GetOwningPawn<AWarriorHeroCharacter>()->GetShieldCollisionBox() : GetHeroCurrentEquippedWeapon()->GetWeaponCollisionBox();
	return ClosestPointInBox(*Box, Target.GetActorLocation());
}

void UHeroCombatComponent::PlayShieldHit(const AWarriorEnemyCharacter& Enemy, const FVector& Point, bool bHeavy) const
{
	Enemy.GetFeedbackComponent()->PlayHit(Point, bHeavy, ShieldHitSound);
}

void UHeroCombatComponent::ToggleBodyCollsionBoxCollision(bool bShouldEnable, EToggleDamageType ToggleDamageType)
{
	const AWarriorHeroCharacter* Hero = GetOwningPawn<AWarriorHeroCharacter>();
	UBoxComponent* Box = Hero->GetShieldCollisionBox();
	const UStaticMesh* Shield = Hero->GetShieldMesh()->GetStaticMesh();
	if (bShouldEnable && Shield && ToggleDamageType == EToggleDamageType::LeftHand)
	{
		const FBoxSphereBounds Bounds = Shield->GetBounds();
		Box->SetRelativeLocation(Bounds.Origin);
		Box->SetBoxExtent(Bounds.BoxExtent);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		return;
	}
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OverlappedActors.Empty();
}

void UHeroCombatComponent::StartHitStop(float RealSeconds)
{
	if (RealSeconds <= 0.f)
	{
		return;
	}
	FTSTicker::RemoveTicker(HitStopHandle);
	UGameplayStatics::SetGlobalTimeDilation(this, HitStopTimeDilation);
	// 월드 타이머는 느려진 게임 시간으로 흐르므로 실제 시간으로 도는 코어 티커로 되돌린다
	HitStopHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		HitStopHandle.Reset();
		return false;
	}), RealSeconds);
}

void UHeroCombatComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	// 멈춤 도중에 사라지면 되돌릴 티커가 불리지 않아 게임이 느린 채로 남는다
	if (HitStopHandle.IsValid())
	{
		FTSTicker::RemoveTicker(HitStopHandle);
		HitStopHandle.Reset();
		if (GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		}
	}
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UHeroCombatComponent::OnWeaponPulledFromTargetActor(AActor* InteractedActor)
{
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		GetOwningPawn(),
		WarriorGameplayTags::Player_Event_HitPause,
		FGameplayEventData()
	);
}
