#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_Skill.h"
#include "HeroGameplayAbility_WeaponSkill.generated.h"

class UGameplayEffect;

/**
 * Q: 방패가 없을 때 든 무기의 기술. 동작과 세기는 무기 데이터(SkillMontage, SkillDamageScale)가 정한다.
 * 공격 능력이라 연타처럼 이음 지점에서 이어지고, 구르기로 끊을 수 있다.
 */
UCLASS()
class WARRIOR_API UHeroGameplayAbility_WeaponSkill : public UHeroGameplayAbility_Skill
{
	GENERATED_BODY()

public:
	UHeroGameplayAbility_WeaponSkill();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual bool HasRequiredEquipment(const AWarriorHeroCharacter& Hero) const override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (Categories = "GameplayCue"))
	FGameplayTag WeaponHitSoundGameplayCueTag;

private:
	UFUNCTION()
	void OnMeleeHit(FGameplayEventData Payload);
};
