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
