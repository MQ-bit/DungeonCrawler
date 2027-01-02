#pragma once

#include "CoreMinimal.h"

enum class EWarriorEquipLoad : uint8
{
	Light,
	Medium,
	Heavy
};

/** 입은 것과 가방에 든 것의 무게가 구르기, 이동 속도, 달리기 스태미나를 정한다. 경계와 맞지 않는 시간은 엘든링의 값(30fps 기준 13, 13, 12프레임)이다. */
namespace WarriorEquipLoad
{
	constexpr float MaxWeight = 60.f;
	constexpr float MediumRatio = 0.3f;
	constexpr float HeavyRatio = 0.7f;

	inline EWarriorEquipLoad GetTier(float Weight)
	{
		// 18 / 60처럼 경계에 딱 걸린 값이 float 오차로 아래 단계가 되지 않게 한다
		const float Ratio = Weight / MaxWeight + UE_KINDA_SMALL_NUMBER;
		return Ratio >= HeavyRatio ? EWarriorEquipLoad::Heavy : Ratio >= MediumRatio ? EWarriorEquipLoad::Medium : EWarriorEquipLoad::Light;
	}

	inline int32 GetPercent(float Weight)
	{
		return FMath::FloorToInt32(Weight / MaxWeight * 100.f + UE_KINDA_SMALL_NUMBER);
	}

	/** 구르기 클립이 원래 나아가는 거리(약 4.2m, 3.3m, 2.5m)보다 많이 늘리면 발이 미끄러진다. */
	inline float GetRollDistance(EWarriorEquipLoad Tier)
	{
		return Tier == EWarriorEquipLoad::Heavy ? 270.f : Tier == EWarriorEquipLoad::Medium ? 350.f : 450.f;
	}

	/** 이동 키 없이 물러나는 거리. 클립은 3.2m를 뛰지만 구르기보다 짧게 쓴다. */
	inline float GetBackstepDistance(EWarriorEquipLoad Tier)
	{
		return Tier == EWarriorEquipLoad::Heavy ? 130.f : Tier == EWarriorEquipLoad::Medium ? 165.f : 200.f;
	}

	inline float GetRollInvincibleSeconds(EWarriorEquipLoad Tier)
	{
		return Tier == EWarriorEquipLoad::Heavy ? 12.f / 30.f : 13.f / 30.f;
	}

	inline float GetMoveSpeedScale(EWarriorEquipLoad Tier)
	{
		return Tier == EWarriorEquipLoad::Heavy ? 0.85f : Tier == EWarriorEquipLoad::Medium ? 0.95f : 1.f;
	}

	inline float GetSprintDrainPerSecond(EWarriorEquipLoad Tier)
	{
		return Tier == EWarriorEquipLoad::Heavy ? 20.f : 15.f;
	}
}
