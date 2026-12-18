#pragma once

#include "CoreMinimal.h"

namespace WarriorDamageMath
{
	/** (BaseDamage + AttackPower) × ComboMultiplier × 100 ÷ (100 + max(TargetDefensePower, 0)) */
	inline float ComputeFinalDamage(float BaseDamage, float AttackPower, float ComboMultiplier, float TargetDefensePower)
	{
		return (BaseDamage + AttackPower) * ComboMultiplier * 100.f / (100.f + FMath::Max(TargetDefensePower, 0.f));
	}
}
