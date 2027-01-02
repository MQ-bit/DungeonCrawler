#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "Items/WarriorItemTypes.h"
#include "HeroGameplayAbility_DrinkPotion.generated.h"

/** 허리띠의 포션을 DrinkSeconds 동안 마신다. 마시기 시작할 때 허리띠에서 빼고, 끊기면 돌려준다. */
UCLASS(Abstract)
class WARRIOR_API UHeroGameplayAbility_DrinkPotion : public UWarriorHeroGameplayAbility
{
	GENERATED_BODY()

public:
	UHeroGameplayAbility_DrinkPotion();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UPROPERTY(EditDefaultsOnly, Category = "Potion")
	EWarriorPotionType PotionType = EWarriorPotionType::Health;

	UPROPERTY(EditDefaultsOnly, Category = "Potion")
	float DrinkSeconds = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Potion")
	TSubclassOf<UGameplayEffect> PotionEffect;

	/** 마시는 동안 재생한다. 능력이 끝나거나 끊기면 같이 멈춘다. 무기를 든 손으로 마시는 동작이라 그동안 꺼낸 무기는 숨긴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Potion")
	TObjectPtr<UAnimMontage> DrinkMontage;

	/** 마시는 동안 오른손에 드는 병 */
	UPROPERTY(EditDefaultsOnly, Category = "Potion")
	TObjectPtr<UStaticMesh> BottleMesh;

	/** 오른손 뼈(hand_r) 기준 병의 자리 */
	UPROPERTY(EditDefaultsOnly, Category = "Potion")
	FTransform BottleTransform = FTransform(FRotator::ZeroRotator, FVector(-9.f, 5.f, -7.f), FVector(0.38f));

	/** 다 마셨을 때 낼 소리 */
	UPROPERTY(EditDefaultsOnly, Category = "Potion")
	TObjectPtr<USoundBase> DrinkSound;

private:
	UFUNCTION()
	void OnDrinkFinished();

	UFUNCTION()
	void OnHitWhileDrinking(FGameplayEventData Payload);

	bool bHoldingPotion = false;

	TWeakObjectPtr<AActor> HiddenWeapon;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Bottle;
};
