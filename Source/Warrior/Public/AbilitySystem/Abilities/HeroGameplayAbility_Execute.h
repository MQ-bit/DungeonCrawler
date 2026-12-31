#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "HeroGameplayAbility_Execute.generated.h"

class AWarriorEnemyCharacter;
class UGameplayEffect;

/**
 * 그로기에 빠진 적을 근접 공격으로 맞히면 켜지는 처형. 적을 짝 모션 자리에 세우고 둘이 같이 모션을 재생한다.
 * 무기에 처형이 여럿이면 무작위로 고르되 같은 것을 연달아 쓰지 않는다.
 * 하는 동안 주인공은 무적이고 다른 능력을 쓸 수 없다. Player.Event.Execute 이벤트의 Target이 처형 대상이다.
 */
UCLASS()
class WARRIOR_API UHeroGameplayAbility_Execute : public UWarriorHeroGameplayAbility
{
	GENERATED_BODY()

public:
	UHeroGameplayAbility_Execute();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Execute")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	/** 무기 기본 피해에 이 배율을 곱해 준다 */
	UPROPERTY(EditDefaultsOnly, Category = "Execute")
	float DamageScale = 4.f;

private:
	UFUNCTION()
	void OnMontageEnded();

	FName LastMotion;

	TWeakObjectPtr<AWarriorEnemyCharacter> Victim;
};
