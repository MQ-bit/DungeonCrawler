#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_HeroPotions.generated.h"

/** 5초 동안 1초마다 최대 체력의 8%를 채운다. */
UCLASS()
class WARRIOR_API UGE_PotionHealth : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_PotionHealth();
};

/** 마나를 즉시 50 채운다. */
UCLASS()
class WARRIOR_API UGE_PotionMana : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_PotionMana();
};
