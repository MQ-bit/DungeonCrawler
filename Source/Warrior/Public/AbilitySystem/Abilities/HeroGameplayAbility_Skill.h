#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "HeroGameplayAbility_Skill.generated.h"

class UAnimMontage;
class UMaterialInterface;
class UNiagaraSystem;

/**
 * 마나를 쓰고 쿨다운이 있는 기술. 비용과 쿨다운을 에셋 없이 이 클래스의 값으로 처리하고,
 * 부여될 때 입력 태그 칸에 아이콘을, 쓸 때 쿨다운을 HUD에 알린다.
 */
UCLASS(Abstract)
class WARRIOR_API UHeroGameplayAbility_Skill : public UWarriorHeroGameplayAbility
{
	GENERATED_BODY()

public:
	UHeroGameplayAbility_Skill();

	float GetManaCost() const { return ManaCost; }
	const TSoftObjectPtr<UMaterialInterface>& GetSkillIcon() const { return SkillIcon; }

	/** 이 기술에 필요한 장비를 끼고 있으면 true. 거짓이면 HUD가 못 쓰는 기술로 보인다. */
	virtual bool HasRequiredEquipment(const AWarriorHeroCharacter& Hero) const { return true; }

	//~ Begin UGameplayAbility Interface
	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual const FGameplayTagContainer* GetCooldownTags() const override;
	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	//~ End UGameplayAbility Interface

protected:
	/** 비용과 쿨다운을 치르고 HUD에 쿨다운을 알린다. 실패하면 능력을 끝내고 false */
	bool CommitSkill();

	/** 몽타주가 있으면 재생하고 끝날 때 능력을 끝낸다. 없으면 바로 끝낸다. */
	void PlayMontageThenEnd();

	UFUNCTION()
	void OnMontageEnded();

	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "0"))
	float ManaCost = 30.f;

	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (ClampMin = "0"))
	float CooldownSeconds = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Skill", meta = (Categories = "Player.Cooldown"))
	FGameplayTag CooldownTag;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	TSoftObjectPtr<UMaterialInterface> SkillIcon;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	TObjectPtr<UAnimMontage> SkillMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	TObjectPtr<UNiagaraSystem> SkillEffect;

private:
	FGameplayTag FindInputTag(const FGameplayAbilitySpec& Spec) const;

	mutable FGameplayTagContainer CooldownTags;
};
