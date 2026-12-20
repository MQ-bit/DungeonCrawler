#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "WarriorTestInputListener.generated.h"

/** 자동 테스트 전용: 능력 입력 바인딩의 콜백 대상 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestInputListener : public UObject
{
	GENERATED_BODY()

public:
	void OnPressed(FGameplayTag InputTag) {}
	void OnReleased(FGameplayTag InputTag) {}
};
