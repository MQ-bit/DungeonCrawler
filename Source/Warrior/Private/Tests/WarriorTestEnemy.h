#pragma once

#include "CoreMinimal.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "WarriorTestEnemy.generated.h"

/** 자동 테스트 전용: 시작 데이터 없이 만들 수 있게 AI가 빙의하지 않는 적 */
UCLASS(NotBlueprintable, HideDropdown)
class AWarriorTestEnemyCharacter : public AWarriorEnemyCharacter
{
	GENERATED_BODY()

public:
	AWarriorTestEnemyCharacter()
	{
		AutoPossessAI = EAutoPossessAI::Disabled;
	}
};
