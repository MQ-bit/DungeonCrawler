#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "WarriorTestPercentListener.generated.h"

/** 자동 테스트 전용: 동적 델리게이트로 받은 마지막 비율을 기록한다 */
UCLASS(NotBlueprintable, HideDropdown)
class UWarriorTestPercentListener : public UObject
{
	GENERATED_BODY()

public:
	float LastPercent = -1.f;

	UFUNCTION()
	void OnPercentChanged(float NewPercent) { LastPercent = NewPercent; }
};
