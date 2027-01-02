// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/GEExecCalc/GEExecCalc_DamageTaken.h"
#include "Abilities/GameplayAbility.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "AbilitySystem/WarriorDamageMath.h"
#include "WarriorGameplayTags.h"
#include "WarriorDebugHelper.h"

namespace
{
	constexpr float GroggyDamageMultiplier = 2.f;
	// 공격력에 곱하면 공격력이 0인 시작 장비에서는 늘지 않아 피해에 곱한다
	constexpr float WarCryDamageMultiplier = 1.2f;
	constexpr float HeavyAttackDamageMultiplier = 1.6f;
	constexpr float HeavySkillDamageMultiplier = 1.15f;
}

struct FWarriorDamageCapture
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(AttackPower)
	DECLARE_ATTRIBUTE_CAPTUREDEF(DefensePower)
	DECLARE_ATTRIBUTE_CAPTUREDEF(DamageTaken)

	FWarriorDamageCapture()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(UWarriorAttributeSet, AttackPower, Source, false)
			DEFINE_ATTRIBUTE_CAPTUREDEF(UWarriorAttributeSet, DefensePower, Target, false)
			DEFINE_ATTRIBUTE_CAPTUREDEF(UWarriorAttributeSet, DamageTaken, Target, false)
	}
};

static const FWarriorDamageCapture& GetWarriorDamageCapture()
{
	static FWarriorDamageCapture WarriorDamageCapture;
	return WarriorDamageCapture;
}

UGEExecCalc_DamageTaken::UGEExecCalc_DamageTaken()
{
	/*Slow way of doing capture*/
	//FProperty* AttackPowerProperty = FindFieldChecked<FProperty>(
	//	UWarriorAttributeSet::StaticClass(),
	//	GET_MEMBER_NAME_CHECKED(UWarriorAttributeSet,AttackPower)
	//);

	//FGameplayEffectAttributeCaptureDefinition AttackPowerCaptureDefinition(
	//	AttackPowerProperty,
	//	EGameplayEffectAttributeCaptureSource::Source,
	//	false
	//);

	//RelevantAttributesToCapture.Add(AttackPowerCaptureDefinition);

	RelevantAttributesToCapture.Add(GetWarriorDamageCapture().AttackPowerDef);
	RelevantAttributesToCapture.Add(GetWarriorDamageCapture().DefensePowerDef);
	RelevantAttributesToCapture.Add(GetWarriorDamageCapture().DamageTakenDef);
}

void UGEExecCalc_DamageTaken::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& EffectSpec = ExecutionParams.GetOwningSpec();

	/*EffectSpec.GetContext().GetSourceObject();
	EffectSpec.GetContext().GetAbility();
	EffectSpec.GetContext().GetInstigator();
	EffectSpec.GetContext().GetEffectCauser();*/

	FAggregatorEvaluateParameters EvaluateParameters;
	EvaluateParameters.SourceTags = EffectSpec.CapturedSourceTags.GetAggregatedTags();
	EvaluateParameters.TargetTags = EffectSpec.CapturedTargetTags.GetAggregatedTags();

	if (EvaluateParameters.TargetTags->HasTagExact(WarriorGameplayTags::Shared_Status_Invincible))
	{
		return;
	}

	float SourceAttackPower = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(GetWarriorDamageCapture().AttackPowerDef, EvaluateParameters, SourceAttackPower);
	//Debug::Print(TEXT("SourceAttackPower"), SourceAttackPower);
	float BaseDamage = 0.f;
	int32 UsedLightAttckComboCount = 0;
	int32 UsedHeavyAttackComboCount = 0;

	for (const TPair<FGameplayTag, float>& TagMagnitude : EffectSpec.SetByCallerTagMagnitudes)
	{
		if (TagMagnitude.Key.MatchesTagExact(WarriorGameplayTags::Shared_SetByCaller_BaseDamage))
		{
			BaseDamage = TagMagnitude.Value;
			//Debug::Print(TEXT("BaseDamage"), BaseDamage);
		}

		if (TagMagnitude.Key.MatchesTagExact(WarriorGameplayTags::Player_SetByCaller_AttackType_Light))
		{
			UsedLightAttckComboCount = TagMagnitude.Value;
			//Debug::Print(TEXT("UsedLightAttckComboCount"), UsedLightAttckComboCount);
		}

		if (TagMagnitude.Key.MatchesTagExact(WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy))
		{
			UsedHeavyAttackComboCount = TagMagnitude.Value;
			//Debug::Print(TEXT("UsedHeavyAttackComboCount"), UsedHeavyAttackComboCount);
		}
	}

	float TargetDefensePower = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(GetWarriorDamageCapture().DefensePowerDef, EvaluateParameters, TargetDefensePower);
	//Debug::Print(TEXT("TargetDefensePower"), TargetDefensePower);

	float ComboMultiplier = 1.f;
	if (UsedLightAttckComboCount != 0)
	{
		ComboMultiplier *= (UsedLightAttckComboCount - 1) * 0.05f + 1.f;
	}
	if (UsedHeavyAttackComboCount != 0)
	{
		// 방패 돌진과 무기 기술도 강공격 표시를 쓰므로, 길게 눌러 치는 강공격은 능력 태그로 가린다
		const UGameplayAbility* Ability = EffectSpec.GetContext().GetAbility();
		const bool bHeavyAttack = Ability && Ability->GetAssetTags().HasTag(WarriorGameplayTags::Player_Ability_Attack_Heavy);
		ComboMultiplier *= (UsedHeavyAttackComboCount - 1) * 0.15f + (bHeavyAttack ? HeavyAttackDamageMultiplier : HeavySkillDamageMultiplier);
	}

	float FinalDamageDone = WarriorDamageMath::ComputeFinalDamage(BaseDamage, SourceAttackPower, ComboMultiplier, TargetDefensePower);
	if (EvaluateParameters.TargetTags->HasTagExact(WarriorGameplayTags::Enemy_Status_Groggy))
	{
		FinalDamageDone *= GroggyDamageMultiplier;
	}
	if (EvaluateParameters.SourceTags->HasTagExact(WarriorGameplayTags::Player_Status_WarCry))
	{
		FinalDamageDone *= WarCryDamageMultiplier;
	}
	//Debug::Print(TEXT("FinalDamageDone"), FinalDamageDone);

	if (FinalDamageDone > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(
			FGameplayModifierEvaluatedData(
				GetWarriorDamageCapture().DamageTakenProperty,
				EGameplayModOp::Override,
				FinalDamageDone
			)
		);
	}
}