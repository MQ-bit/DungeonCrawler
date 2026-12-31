#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "HeroGameplayAbility_OpenChest.generated.h"

class AWarriorTreasureChest;

/** 이벤트로 받은 상자를 OpenSeconds 동안 연다. 그동안 다른 행동을 못 하고, 맞거나 자리를 벗어나면 처음부터 다시 열어야 한다. */
UCLASS()
class WARRIOR_API UHeroGameplayAbility_OpenChest : public UWarriorHeroGameplayAbility
{
	GENERATED_BODY()

public:
	UHeroGameplayAbility_OpenChest();

protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	UPROPERTY(EditDefaultsOnly, Category = "Chest")
	float OpenSeconds = 2.f;

	/** 뚜껑이 OpenSeconds에 다 들리도록 재생 속도를 맞춰 둔다. 두 손을 쓰는 동작이라 그동안 꺼낸 무기는 숨긴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Chest")
	TObjectPtr<UAnimMontage> OpenMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Chest")
	TObjectPtr<USoundBase> OpenSound;

private:
	UFUNCTION()
	void OnOpenFinished();

	UFUNCTION()
	void OnHitWhileOpening(FGameplayEventData Payload);

	void CancelIfMoved();

	TWeakObjectPtr<AWarriorTreasureChest> Chest;
	TWeakObjectPtr<AActor> HiddenWeapon;
	TOptional<FVector> StandLocation;
	FTimerHandle MoveCheckTimer;
};
