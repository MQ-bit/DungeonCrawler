#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_HeroSkillCooldown.generated.h"

/** 기술 쿨다운. 길이는 Shared.SetByCaller.Duration, 쿨다운 태그는 사양의 동적 부여 태그로 받는다. */
UCLASS()
class WARRIOR_API UGE_HeroSkillCooldown : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_HeroSkillCooldown();
};
