#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "AbilitySystem/GE_HeroPotions.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_DrinkPotion.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_Execute.h"
#include "AbilitySystem/GEExecCalc/GEExecCalc_DamageTaken.h"
#include "Animation/AnimMontage.h"
#include "Engine/StaticMesh.h"
#include "GameplayEffect.h"
#include "WarriorGameplayTags.h"
#include "WarriorTestAbilities.generated.h"

/** 자동 테스트 전용: 활성화하면 끝내지 않고 켜진 채로 남는 피격 반응 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestHitReactAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UWarriorTestHitReactAbility()
	{
		SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Shared_Ability_HitReact));
	}
};

/** 자동 테스트 전용: 켜진 채로 남는 적의 근접 공격 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestEnemyMeleeAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UWarriorTestEnemyMeleeAbility()
	{
		SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Enemy_Ability_Melee));
		InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	}
};

/** 자동 테스트 전용: 몇 번 켜졌는지 세고, 켜진 채로 남는 약공격 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestLightAttackAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UWarriorTestLightAttackAbility()
	{
		SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Attack_Light_Axe));
		BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack);
		InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	}

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override
	{
		++ActivationCount;
	}

	int32 ActivationCount = 0;
};

/** 자동 테스트 전용: 태그만 있는 강공격 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestHeavyAttackAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UWarriorTestHeavyAttackAbility()
	{
		SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Attack_Heavy_Axe));
	}
};

/** 자동 테스트 전용: 켜진 채로 남아 다른 능력을 막는 구르기 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestRollAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UWarriorTestRollAbility()
	{
		SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Roll));
		ActivationOwnedTags.AddTag(WarriorGameplayTags::Player_Status_Rolling);
		CancelAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack);
		BlockAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack.GetTag().RequestDirectParent());
		InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	}
};

/** 자동 테스트 전용: 켜져 있는 동안 막기 상태 태그를 붙이는 막기 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestBlockAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UWarriorTestBlockAbility()
	{
		SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Block));
		ActivationOwnedTags.AddTag(WarriorGameplayTags::Player_Status_Blocking);
		CancelAbilitiesWithTag.AddTag(WarriorGameplayTags::Player_Ability_Attack);
		InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	}
};

/** 자동 테스트 전용: 마나 포션을 마시는 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestDrinkManaAbility : public UHeroGameplayAbility_DrinkPotion
{
	GENERATED_BODY()

public:
	UWarriorTestDrinkManaAbility()
	{
		PotionType = EWarriorPotionType::Mana;
		PotionEffect = UGE_PotionMana::StaticClass();
	}
};

/** 자동 테스트 전용: 마시는 몽타주가 지정된 마나 포션 능력 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestDrinkMotionAbility : public UWarriorTestDrinkManaAbility
{
	GENERATED_BODY()

public:
	UWarriorTestDrinkMotionAbility()
	{
		DrinkMontage = CreateDefaultSubobject<UAnimMontage>(TEXT("DrinkMontage"));
		BottleMesh = CreateDefaultSubobject<UStaticMesh>(TEXT("BottleMesh"));
	}
};

/** 자동 테스트 전용: 피해 계산만 실행하는 즉시 효과 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestDamageEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UWarriorTestDamageEffect()
	{
		FGameplayEffectExecutionDefinition Execution;
		Execution.CalculationClass = UGEExecCalc_DamageTaken::StaticClass();
		Executions.Add(Execution);
	}
};

/** 자동 테스트 전용: 모션 없이 피해만 주는 처형 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestExecuteAbility : public UHeroGameplayAbility_Execute
{
	GENERATED_BODY()

public:
	UWarriorTestExecuteAbility()
	{
		DamageEffectClass = UWarriorTestDamageEffect::StaticClass();
	}
};
