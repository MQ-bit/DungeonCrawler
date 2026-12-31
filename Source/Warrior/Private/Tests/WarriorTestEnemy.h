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

/** 자동 테스트 전용: 처형 짝 모션이 지정된 적 */
UCLASS(NotBlueprintable, HideDropdown)
class AWarriorTestExecutableEnemyCharacter : public AWarriorTestEnemyCharacter
{
	GENERATED_BODY()

public:
	AWarriorTestExecutableEnemyCharacter()
	{
		ExecutedMontage = CreateDefaultSubobject<UAnimMontage>(TEXT("ExecutedMontage"));
		ExecutedDeathMontage = CreateDefaultSubobject<UAnimMontage>(TEXT("ExecutedDeathMontage"));
	}
};

/** 자동 테스트 전용: 양손 무기용 처형 짝 모션까지 지정된 적 */
UCLASS(NotBlueprintable, HideDropdown)
class AWarriorTestBothHandsExecutableEnemyCharacter : public AWarriorTestExecutableEnemyCharacter
{
	GENERATED_BODY()

public:
	AWarriorTestBothHandsExecutableEnemyCharacter()
	{
		BothHandsExecutedMontage = CreateDefaultSubobject<UAnimMontage>(TEXT("BothHandsExecutedMontage"));
		BothHandsExecutedDeathMontage = CreateDefaultSubobject<UAnimMontage>(TEXT("BothHandsExecutedDeathMontage"));
	}
};
