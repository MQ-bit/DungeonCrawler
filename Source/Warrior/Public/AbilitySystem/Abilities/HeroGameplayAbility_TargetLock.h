// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "HeroGameplayAbility_TargetLock.generated.h"

class UWarriorWidgetBase;
class UInputMappingContext;
class AWarriorEnemyCharacter;

namespace WarriorTargetLockRules
{
	struct FView;
}

/**
 * 
 */
UCLASS()
class WARRIOR_API UHeroGameplayAbility_TargetLock : public UWarriorHeroGameplayAbility
{
	GENERATED_BODY()

protected:
	//~ Begin UGameplayAbility Interface
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	//~ End UGameplayAbility Interface

	UFUNCTION(BlueprintCallable)
	void OnTargetLockTick(float DeltaTime);

	UFUNCTION(BlueprintCallable)
	void SwitchTarget(const FGameplayTag& InSwitchDirectionTag);

private:
	bool GetView(WarriorTargetLockRules::FView& OutView);
	void DrawTargetLockWidget();
	void SetTargetLockWidgetPosition(bool bSeen);
	void InitTargetLockMovement();
	void InitTargetLockMappingContext();

	void CancelTargetLockAbility();
	void CleanUp();
	void ResetTargetLockMovement();
	void ResetTargetLockMappingContext();

	UPROPERTY(EditDefaultsOnly, Category = "Target Lock")
	float TargetLockMaxWalkSpeed = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Target Lock")
	UInputMappingContext* TargetLockMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Target Lock", meta = (ToolTip = "적이 3m 안에 있을 때 내려다보는 각도 (도)"))
	float TargetLockCameraOffsetDistance = 20.f;

	UPROPERTY(EditDefaultsOnly, Category = "Target Lock", meta = (ToolTip = "적이 10m 밖에 있을 때 내려다보는 각도 (도)"))
	float TargetLockFarCameraOffsetDistance = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Target Lock")
	TSubclassOf<UWarriorWidgetBase> TargetLockWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Target Lock", meta = (ClampMin = "0", ToolTip = "카메라가 적 쪽으로 도는 빠르기. 클수록 바짝 따라간다"))
	float TargetLockRotationInterpSpeed = 8.f;

	UPROPERTY(EditDefaultsOnly, Category = "Target Lock", meta = (ClampMin = "0", ToolTip = "몸이 적 쪽으로 도는 속도 (도/초)"))
	float BodyTurnSpeed = 1080.f;

	UPROPERTY()
	AWarriorEnemyCharacter* CurrentLockedActor;

	double LastSeenTime = 0.0;

	UPROPERTY()
	UWarriorWidgetBase* DrawnTargetLockWidget;

	UPROPERTY()
	FVector2D TargetLockWidgetSize = FVector2D::ZeroVector;
	
};
