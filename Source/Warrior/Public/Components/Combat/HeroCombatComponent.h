// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Combat/PawnCombatComponent.h"
#include "Containers/Ticker.h"
#include "Items/WarriorEquipLoad.h"
#include "HeroCombatComponent.generated.h"

class AWarriorEnemyCharacter;
class AWarriorHeroWeapon;
struct FWarriorExecution;
/**
 * 
 */
UCLASS()
class WARRIOR_API UHeroCombatComponent : public UPawnCombatComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	AWarriorHeroWeapon* GetHeroCarriedWeaponByTag(FGameplayTag InWeaponTag) const;

	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	AWarriorHeroWeapon* GetHeroCurrentEquippedWeapon() const;

	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	float GetHeroCurrentEquippWeaponDamageAtLevel(float InLevel) const;

	/** 든 무기에 막는 자세가 지정돼 있으면 그것, 아니면 Fallback. 막기 능력이 재생할 몽타주를 고를 때 쓴다. */
	UFUNCTION(BlueprintPure, Category = "Warrior|Combat")
	UAnimMontage* GetGuardMontageOr(UAnimMontage* Fallback) const;

	/** 장비 무게에 맞는 구르기. 든 무기에 지정돼 있으면 그것, 무기를 들지 않았으면 Fallback 셋 중 하나 */
	UFUNCTION(BlueprintPure, Category = "Warrior|Combat")
	UAnimMontage* GetRollMontageOr(UAnimMontage* Fallback, UAnimMontage* LightFallback, UAnimMontage* HeavyFallback) const;

	UFUNCTION(BlueprintPure, Category = "Warrior|Combat")
	float GetRollDistance() const;

	/** 전력 질주 중이거나 구르는 동안 누른 약공격이면 든 무기의 그 동작, 아니면 Fallback */
	UFUNCTION(BlueprintPure, Category = "Warrior|Combat")
	UAnimMontage* GetMoveAttackMontageOr(UAnimMontage* Fallback) const;

	EWarriorEquipLoad GetEquipLoad() const;

	/** 든 무기의 처형 가운데 지금 Enemy에게 쓸 수 있는 것들 */
	TArray<FWarriorExecution> FindExecutions(const AWarriorEnemyCharacter& Enemy) const;

	virtual void OnHitTargetActor(AActor* HitActor) override;
	virtual void OnWeaponPulledFromTargetActor(AActor* InteractedActor) override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

	/** 맞는 순간 게임 전체를 잠깐 느리게 한다. 길이는 게임 시간이 아니라 실제 시간(초)이다. */
	void StartHitStop(float RealSeconds);

	UPROPERTY(EditDefaultsOnly, Category = "Warrior|HitStop")
	float LightHitStopSeconds = 0.07f;

	/** 강공격과 방패 돌진 */
	UPROPERTY(EditDefaultsOnly, Category = "Warrior|HitStop")
	float HeavyHitStopSeconds = 0.12f;

	UPROPERTY(EditDefaultsOnly, Category = "Warrior|HitStop")
	float HitStopTimeDilation = 0.1f;

protected:
	/** LeftHand는 왼손에 든 방패다. 방패가 없으면 켜지지 않는다. */
	virtual void ToggleBodyCollsionBoxCollision(bool bShouldEnable, EToggleDamageType ToggleDamageType) override;

private:
	FTSTicker::FDelegateHandle HitStopHandle;
};
