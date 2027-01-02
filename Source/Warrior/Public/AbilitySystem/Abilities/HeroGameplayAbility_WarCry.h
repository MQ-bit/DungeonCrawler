#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_Skill.h"
#include "HeroGameplayAbility_WarCry.generated.h"

class AWarriorHeroCharacter;

/** R: 주변 적을 움찔하게 하고 잠깐 공격력과 스태미나 회복을 올린다. */
UCLASS()
class WARRIOR_API UHeroGameplayAbility_WarCry : public UHeroGameplayAbility_Skill
{
	GENERATED_BODY()

public:
	UHeroGameplayAbility_WarCry();

	/** Radius 안 적에게 움찔을, 주인공에게 버프를 건다. 맞은 적 수를 돌려준다. */
	static int32 ApplyWarCry(AWarriorHeroCharacter* Hero, float Radius);

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "0"))
	float Radius = 600.f;

private:
	/** 몽타주의 Player.Event.ActivateRage 알림에서 외친다. 그 전에 끊기면 효과도 없다. */
	UFUNCTION()
	void OnShout(FGameplayEventData Payload);
};
