#pragma once

#include "CoreMinimal.h"

class AWarriorEnemyCharacter;

/** 대상 고정: 누구를 잡고, 누구로 넘기고, 언제 놓는지 */
namespace WarriorTargetLockRules
{
	constexpr float PickDistance = 2000.f;
	/** 잡는 거리보다 길다. 같으면 경계에서 잡자마자 놓친다 */
	constexpr float KeepDistance = 2500.f;
	constexpr float UnseenSeconds = 1.5f;

	struct WARRIOR_API FView
	{
		const AActor* Hero = nullptr;
		FVector Location = FVector::ZeroVector;
		float Yaw = 0.f;

		/** 화면 가운데에서 오른쪽이 +인 각도 */
		float DegreesFromCenter(const AActor& Target) const;
		bool CanSee(const AWarriorEnemyCharacter& Target) const;
		bool IsInRange(const AWarriorEnemyCharacter& Target, float MaxDistance) const;
	};

	/** 표시를 붙이고 가림을 재는 자리 (가슴 높이) */
	WARRIOR_API FVector GetAimPoint(const AWarriorEnemyCharacter& Target);

	/** 화면 가운데에 가까울수록, 같은 방향이면 가까울수록 먼저 잡는다 */
	WARRIOR_API AWarriorEnemyCharacter* FindTarget(const FView& View);

	/** 고정한 적이 죽은 뒤. 화면 안에서 지금 때릴 수 있는 적이 가운데의 먼 적보다 먼저다 */
	WARRIOR_API AWarriorEnemyCharacter* FindTargetAfterKill(const FView& View);

	/** 화면에서 Current 바로 옆에 있는 적. bToRight면 오른쪽, 아니면 왼쪽 */
	WARRIOR_API AWarriorEnemyCharacter* FindNextTarget(const FView& View, const AWarriorEnemyCharacter& Current, bool bToRight);

	/** 마우스나 스틱을 튕긴 것만 골라낸다. 손이 떨리거나 천천히 밀린 것은 버린다 */
	struct WARRIOR_API FFlick
	{
		/** 튕긴 순간에만 오른쪽 1, 왼쪽 -1. 입력이 멎을 때까지 한 번만 센다 */
		int32 Add(float InputX, double Now);

	private:
		float Amount = 0.f;
		double LastTime = -1.0;
		bool bCounted = false;
	};
}
