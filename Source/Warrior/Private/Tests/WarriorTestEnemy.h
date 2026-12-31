#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimMontage.h"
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

/** 자동 테스트 전용: 막히면 0.8초 동안 튕겨 나는 적 */
UCLASS(NotBlueprintable, HideDropdown)
class AWarriorTestRecoilingEnemyCharacter : public AWarriorTestEnemyCharacter
{
	GENERATED_BODY()

public:
	AWarriorTestRecoilingEnemyCharacter()
	{
		BlockedMontage = CreateDefaultSubobject<UAnimMontage>(TEXT("BlockedMontage"));
		BlockedMontage->SetCompositeLength(0.8f);
	}
};

/** 자동 테스트 전용: 처형 Test_A, Test_B의 짝 모션이 지정된 적 */
UCLASS(NotBlueprintable, HideDropdown)
class AWarriorTestExecutableEnemyCharacter : public AWarriorTestEnemyCharacter
{
	GENERATED_BODY()

public:
	AWarriorTestExecutableEnemyCharacter()
	{
		FWarriorExecutedMotion Pair;
		Pair.Montage = CreateDefaultSubobject<UAnimMontage>(TEXT("ExecutedMontage"));
		Pair.DeathMontage = CreateDefaultSubobject<UAnimMontage>(TEXT("ExecutedDeathMontage"));
		ExecutedMotions.Add(TEXT("Test_A"), Pair);
		ExecutedMotions.Add(TEXT("Test_B"), Pair);
	}
};
