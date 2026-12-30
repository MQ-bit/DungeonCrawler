// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "WarriorTypes/WarriorStructTypes.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "WarriorAbilitySystemComponent.generated.h"

/**
 * 
 */
UCLASS()
class WARRIOR_API UWarriorAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	void OnAbilityInputPressed(const FGameplayTag& InInputTag);
	void OnAbilityInputReleased(const FGameplayTag& InInputTag);

	UFUNCTION(BlueprintCallable, Category = "Warrior|Ability", meta = (ApplyLevel = "1"))
		void GrantHeroWeaponAbilities(const TArray<FWarriorHeroAbilitySet>& InDefaultWeaponAbilities,const TArray<FWarriorHeroSpecialAbilitySet>& InSpecialWeaponAbilities, int32 ApplyLevel,TArray<FGameplayAbilitySpecHandle>& OutGrantedAbilitySpecHandles);

	UFUNCTION(BlueprintCallable, Category = "Warrior|Ability")
	void RemovedGrantedHeroWeaponAbilities(UPARAM(ref) TArray<FGameplayAbilitySpecHandle>& InSpecHandlesToRemove);

	UFUNCTION(BlueprintCallable, Category = "Warrior|Ability")
	bool TryActivateAbilityByTag(FGameplayTag AbilityTagToActivate);

	/** 공격과 무기 특수 능력 몽타주는 AttackSpeed만큼 빨라진다. 몽타주를 재생하는 모든 태스크가 이 함수를 거친다. */
	virtual float PlayMontage(UGameplayAbility* AnimatingAbility, FGameplayAbilityActivationInfo ActivationInfo, UAnimMontage* Montage, float InPlayRate, FName StartSectionName = NAME_None, float StartTimeSeconds = 0.0f) override;

	float GetAttackMontagePlayRate(const FGameplayTagContainer& AbilityTags, float InPlayRate) const;

	/** 공격과 무기 특수 능력의 AssetTags. 공격 속도와 장비 교체 금지가 같은 묶음을 쓴다. */
	static const FGameplayTagContainer& GetAttackAbilityTags();

	/** 재생 중인 공격이 다음 공격으로 넘어갈 수 있는 지점에 왔다. 조금 먼저 누른 공격 입력이 있으면 바로 잇는다. */
	void OpenComboLink();

	bool IsAttacking() const { return FindActiveAttack() != nullptr; }

	/** 넘어갈 수 있는 지점보다 이만큼 먼저 뗀 공격까지 받아 둔다(초) */
	static constexpr float ComboInputBufferSeconds = 0.4f;

private:
	const FGameplayAbilitySpec* FindActiveAttack() const;

	bool bComboLinkOpen = false;
	FGameplayTag BufferedAttackInput;
	double BufferedAttackTime = 0.0;
};
