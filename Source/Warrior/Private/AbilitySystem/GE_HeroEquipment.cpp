#include "AbilitySystem/GE_HeroEquipment.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "WarriorGameplayTags.h"

UGE_HeroEquipment::UGE_HeroEquipment()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	const TPair<FGameplayTag, FGameplayAttribute> StatAttributes[] = {
		{WarriorGameplayTags::Stat_MaxHealth, UWarriorAttributeSet::GetMaxHealthAttribute()},
		{WarriorGameplayTags::Stat_AttackPower, UWarriorAttributeSet::GetAttackPowerAttribute()},
		{WarriorGameplayTags::Stat_DefensePower, UWarriorAttributeSet::GetDefensePowerAttribute()},
		{WarriorGameplayTags::Stat_MovementSpeed, UWarriorAttributeSet::GetMovementSpeedAttribute()},
		{WarriorGameplayTags::Stat_AttackSpeed, UWarriorAttributeSet::GetAttackSpeedAttribute()},
		{WarriorGameplayTags::Stat_MaxStamina, UWarriorAttributeSet::GetMaxStaminaAttribute()},
		{WarriorGameplayTags::Stat_MaxMana, UWarriorAttributeSet::GetMaxManaAttribute()}
	};
	for (const TPair<FGameplayTag, FGameplayAttribute>& StatAttribute : StatAttributes)
	{
		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = StatAttribute.Key;

		FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = StatAttribute.Value;
		Modifier.ModifierOp = EGameplayModOp::AddBase;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);
	}
}
