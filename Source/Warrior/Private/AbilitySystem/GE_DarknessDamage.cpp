#include "AbilitySystem/GE_DarknessDamage.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "WarriorGameplayTags.h"

UGE_DarknessDamage::UGE_DarknessDamage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat SetByCaller;
	SetByCaller.DataTag = WarriorGameplayTags::Shared_SetByCaller_BaseDamage;
	FGameplayModifierInfo& Damage = Modifiers.AddDefaulted_GetRef();
	Damage.Attribute = UWarriorAttributeSet::GetDamageTakenAttribute();
	// DamageTaken은 비워지지 않는 값이라 더하면 지난 피해까지 다시 들어간다
	Damage.ModifierOp = EGameplayModOp::Override;
	Damage.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
}
