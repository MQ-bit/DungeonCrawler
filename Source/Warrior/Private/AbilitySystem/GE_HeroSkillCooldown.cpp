#include "AbilitySystem/GE_HeroSkillCooldown.h"
#include "WarriorGameplayTags.h"

UGE_HeroSkillCooldown::UGE_HeroSkillCooldown()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = WarriorGameplayTags::Shared_SetByCaller_Duration;
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
}
