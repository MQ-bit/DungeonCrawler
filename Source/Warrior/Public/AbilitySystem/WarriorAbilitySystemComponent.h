// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "WarriorTypes/WarriorEnumTypes.h"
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

	/** 공격이나 구르기가 켜지면 앞 동작의 이음 지점과 받아 둔 입력을 지운다 */
	virtual void NotifyAbilityActivated(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability) override;

	/** 재생 중인 공격이나 구르기가 다음 공격으로 넘어갈 수 있는 지점에 왔다. 조금 먼저 누른 공격 입력이 있으면 바로 잇는다. */
	void OpenComboLink();

	/** 무기 판정이 끝났다. 여기서부터 구르기와 막기가 남은 되돌림을 끊는다. 휘두르는 동안 구르기를 눌렀으면 바로 구른다. */
	void OpenRecoveryCancel();

	/** 누르고 있는 막기가 꺼져 있으면 켠다. 휘두르는 공격이나 무기 꺼내기는 끊지 않는다. 이번에 켜졌으면 true */
	bool TryReactivateHeldAbility();

	double GetHeldInputTime() const { return HeldInputTime; }

	bool IsAttacking() const { return FindActiveAbility(GetAttackAbilityTags()) != nullptr; }

	/** 마지막 공격을 누른 순간의 움직임. 공격이 켜지면 달리기가 멈추고 구르기가 끊겨서 그때는 알 수 없다. */
	EWarriorMoveAttack GetMoveAttack() const { return MoveAttack; }

	/** 넘어갈 수 있는 지점보다 이만큼 먼저 뗀 공격까지 받아 둔다(초). 공격 중에 누른 구르기는 때릴 때까지 기억한다. */
	static constexpr float ComboInputBufferSeconds = 0.4f;

private:
	const FGameplayAbilitySpec* FindActiveAbility(const FGameplayTagContainer& AssetTags) const;

	/** 꺼낸 무기, 장비, 마나, 재사용 시간이 갖춰졌는지. 쓸 수 없는 기술이 하던 공격을 끊지 않게 먼저 본다. */
	bool IsAttackReady(const FGameplayAbilitySpec& Spec) const;

	void ReplayBufferedInput();

	/** 공격을 시작했고 아직 때리지 않았다 */
	bool IsSwingCommitted() const { return !bRecoveryCancelOpen && IsAttacking(); }

	bool bComboLinkOpen = false;
	bool bRecoveryCancelOpen = false;
	EWarriorMoveAttack MoveAttack = EWarriorMoveAttack::None;
	FGameplayTag BufferedInput;
	double BufferedInputTime = 0.0;

	/** 누르고 있는 MustBeHeld 입력 */
	FGameplayTag HeldInput;
	double HeldInputTime = 0.0;
};
