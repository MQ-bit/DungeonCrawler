#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_HeroEquipment.generated.h"

/** 장비 한 개의 스탯. Stat.* 태그마다 SetByCaller 값을 받아 해당 속성에 더한다. */
UCLASS()
class WARRIOR_API UGE_HeroEquipment : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_HeroEquipment();
};
