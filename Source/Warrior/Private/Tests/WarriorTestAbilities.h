#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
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
		InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	}
};
