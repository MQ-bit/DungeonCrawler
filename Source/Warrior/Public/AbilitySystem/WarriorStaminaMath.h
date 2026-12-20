#pragma once

#include "CoreMinimal.h"

namespace WarriorStaminaMath
{
	constexpr float RegenPerSecond = 30.f;
	constexpr float RegenDelay = 0.8f;
	constexpr float BlockingRegenScale = 1.f / 3.f;
	constexpr float SprintDrainPerSecond = 15.f;
	constexpr float SprintRestartThreshold = 20.f;
	constexpr float SprintSpeedScale = 1.5f;
	constexpr float BlockingSpeedScale = 0.5f;

	/** 달리면 줄고, 아니면 마지막으로 쓴 뒤 RegenDelay가 지나야 회복한다. */
	inline float Step(float Current, float Max, float DeltaSeconds, float SecondsSinceSpent, bool bSprinting, bool bBlocking, float RegenScale)
	{
		float Next = Current;
		if (bSprinting)
		{
			Next -= SprintDrainPerSecond * DeltaSeconds;
		}
		else if (SecondsSinceSpent >= RegenDelay)
		{
			Next += RegenPerSecond * RegenScale * (bBlocking ? BlockingRegenScale : 1.f) * DeltaSeconds;
		}
		return FMath::Clamp(Next, 0.f, Max);
	}
}
