#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_DarknessDamage.generated.h"

/** 어둠이 한 번에 주는 피해. 양은 Shared.SetByCaller.BaseDamage로 받고 방어력을 거치지 않는다. */
UCLASS()
class WARRIOR_API UGE_DarknessDamage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_DarknessDamage();
};
