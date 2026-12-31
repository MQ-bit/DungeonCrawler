#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_Skill.h"
#include "HeroGameplayAbility_ShieldCharge.generated.h"

class UGameplayEffect;
class UCurveFloat;

/** Q: 방패를 앞세워 돌진한다. 처음 닿은 적마다 피해를 주고 밀치며 움찔하게 한다. 돌진 중 정면 공격은 비용 없이 막는다. */
UCLASS()
class WARRIOR_API UHeroGameplayAbility_ShieldCharge : public UHeroGameplayAbility_Skill
{
	GENERATED_BODY()

public:
	UHeroGameplayAbility_ShieldCharge();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** 판정 원 안의 적을 지금 맞힐지. 방패가 닿을 거리(ContactDistance)까지는 기다리고, 돌진이 끝날 때는 남은 적을 맞힌다 */
	static bool ShouldHitNow(float ForwardDistance, float ContactDistance, bool bChargeEnded);

	virtual bool HasRequiredEquipment(const AWarriorHeroCharacter& Hero) const override;

protected:
	/** 무기 기본 피해에 이 배율을 곱해 준다 */
	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	float DamageScale = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	float ChargeDistance = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	float ChargeSeconds = 0.4f;

	/** 달려 나가기 전에 방패를 당겨 웅크리는 시간. 이 동안은 움직이지도 맞히지도 않는다 */
	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "0"))
	float WindupSeconds = 0.13f;

	/** 멈춘 뒤 밀친 자세로 버티는 시간 */
	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "0"))
	float RecoverSeconds = 0.15f;

	/** 주인공 앞쪽 이 거리 지점에서 HitRadius 안 적을 맞힌다 */
	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	float HitReach = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	float HitRadius = 110.f;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	float KnockbackSpeed = 600.f;

private:
	UFUNCTION()
	void OnChargeFinished();

	void StartCharge();
	void SweepForTargets(bool bChargeEnded);
	void FinishSkill();

	FTimerHandle SweepTimer;
	FTimerHandle PhaseTimer;

	UPROPERTY()
	TObjectPtr<UCurveFloat> ChargeSpeedCurve;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> HitActors;
};
