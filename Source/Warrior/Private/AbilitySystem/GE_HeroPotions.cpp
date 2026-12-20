#include "AbilitySystem/GE_HeroPotions.h"
#include "AbilitySystem/WarriorAttributeSet.h"

UGE_PotionHealth::UGE_PotionHealth()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	DurationMagnitude = FScalableFloat(5.f);
	Period = 1.f;
	// 적용 순간에도 틱하면 만료 틱까지 6번이 되므로 1~5초에만 채운다
	bExecutePeriodicEffectOnApplication = false;

	FAttributeBasedFloat PercentOfMax;
	PercentOfMax.Coefficient = 0.08f;
	PercentOfMax.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(UWarriorAttributeSet::GetMaxHealthAttribute(), EGameplayEffectAttributeCaptureSource::Target, false);
	FGameplayModifierInfo& Heal = Modifiers.AddDefaulted_GetRef();
	Heal.Attribute = UWarriorAttributeSet::GetCurrentHealthAttribute();
	Heal.ModifierOp = EGameplayModOp::AddBase;
	Heal.ModifierMagnitude = FGameplayEffectModifierMagnitude(PercentOfMax);
}

UGE_PotionMana::UGE_PotionMana()
{
	FGameplayModifierInfo& Mana = Modifiers.AddDefaulted_GetRef();
	Mana.Attribute = UWarriorAttributeSet::GetCurrentManaAttribute();
	Mana.ModifierOp = EGameplayModOp::AddBase;
	Mana.ModifierMagnitude = FScalableFloat(50.f);
}
