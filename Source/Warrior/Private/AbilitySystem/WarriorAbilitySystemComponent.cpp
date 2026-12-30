// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "WarriorGameplayTags.h"

void UWarriorAbilitySystemComponent::OnAbilityInputPressed(const FGameplayTag& InInputTag)
{
	if (!InInputTag.IsValid())
	{
		return;
	}

	for (const FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (!AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InInputTag)) continue;

		if (InInputTag.MatchesTag(WarriorGameplayTags::InputTag_Toggleable) && AbilitySpec.IsActive())	
			{
					CancelAbilityHandle(AbilitySpec.Handle);
			}
			else
			{
				const FGameplayAbilitySpec* ActiveAttack = AbilitySpec.Ability->GetAssetTags().HasAny(GetAttackAbilityTags()) ? FindActiveAttack() : nullptr;
				if (ActiveAttack && !bComboLinkOpen)
				{
					BufferedAttackInput = InInputTag;
					// 강공격 입력은 누르고 있는 동안 한 번만 오므로, 뗄 때까지는 잊지 않는다
					BufferedAttackTime = TNumericLimits<double>::Max();
					return;
				}
				if (ActiveAttack)
				{
					CancelAbilityHandle(ActiveAttack->Handle);
				}
				TryActivateAbility(AbilitySpec.Handle);
			}
	}
}

void UWarriorAbilitySystemComponent::OpenComboLink()
{
	bComboLinkOpen = true;
	if (BufferedAttackInput.IsValid() && GetWorld()->TimeSince(BufferedAttackTime) <= ComboInputBufferSeconds)
	{
		OnAbilityInputPressed(BufferedAttackInput);
	}
}

const FGameplayAbilitySpec* UWarriorAbilitySystemComponent::FindActiveAttack() const
{
	return GetActivatableAbilities().FindByPredicate([](const FGameplayAbilitySpec& Spec)
	{
		return Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasAny(GetAttackAbilityTags());
	});
}

void UWarriorAbilitySystemComponent::OnAbilityInputReleased(const FGameplayTag& InInputTag)
{
	if (InInputTag.IsValid() && InInputTag == BufferedAttackInput)
	{
		BufferedAttackTime = GetWorld()->GetTimeSeconds();
	}

	if (!InInputTag.IsValid() || !InInputTag.MatchesTag(WarriorGameplayTags::InputTag_MustBeHeld))
	{
		return;
	}

	for (const FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities())
	{
		if (AbilitySpec.GetDynamicSpecSourceTags().HasTagExact(InInputTag) && AbilitySpec.IsActive())
		{
			CancelAbilityHandle(AbilitySpec.Handle);
		}
	}
}

void UWarriorAbilitySystemComponent::GrantHeroWeaponAbilities(const TArray<FWarriorHeroAbilitySet>& InDefaultWeaponAbilities, const TArray<FWarriorHeroSpecialAbilitySet>& InSpecialWeaponAbilities,int32 ApplyLevel,TArray<FGameplayAbilitySpecHandle>& OutGrantedAbilitySpecHandles)
{
	if (InDefaultWeaponAbilities.IsEmpty())
	{
		return;
	}

	for (const FWarriorHeroAbilitySet& AbilitySet : InDefaultWeaponAbilities)
	{
		if (!AbilitySet.IsValid()) continue;

		FGameplayAbilitySpec AbilitySpec(AbilitySet.AbilityToGrant);
		AbilitySpec.SourceObject = GetAvatarActor();
		AbilitySpec.Level = ApplyLevel;
		AbilitySpec.GetDynamicSpecSourceTags().AddTag(AbilitySet.InputTag);

		OutGrantedAbilitySpecHandles.AddUnique(GiveAbility(AbilitySpec));
	}

		for (const FWarriorHeroSpecialAbilitySet& AbilitySet : InSpecialWeaponAbilities)
	{
		if(!AbilitySet.IsValid()) continue;

		FGameplayAbilitySpec AbilitySpec(AbilitySet.AbilityToGrant);
		AbilitySpec.SourceObject = GetAvatarActor();
		AbilitySpec.Level = ApplyLevel;
		AbilitySpec.GetDynamicSpecSourceTags().AddTag(AbilitySet.InputTag);

		OutGrantedAbilitySpecHandles.AddUnique(GiveAbility(AbilitySpec));
	}
}

void UWarriorAbilitySystemComponent::RemovedGrantedHeroWeaponAbilities(UPARAM(ref)TArray<FGameplayAbilitySpecHandle>& InSpecHandlesToRemove)
{
	if (InSpecHandlesToRemove.IsEmpty())
	{
		return;
	}

	for (const FGameplayAbilitySpecHandle& SpecHandle : InSpecHandlesToRemove)
	{
		const FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(SpecHandle);
		if (Spec && Spec->Ability->GetAssetTags().HasTag(WarriorGameplayTags::Player_Ability_Unequip_Axe))
		{
			// 이 함수를 부르는 넣기 능력도 무기가 준 것이라, 바로 지우면 넣는 동작이 중간에 끊긴다
			SetRemoveAbilityOnEnd(SpecHandle);
		}
		else if (SpecHandle.IsValid())
		{
			ClearAbility(SpecHandle);
		}
	}

	InSpecHandlesToRemove.Empty();
}

bool UWarriorAbilitySystemComponent::TryActivateAbilityByTag(FGameplayTag AbilityTagToActivate)
{
	check(AbilityTagToActivate.IsValid());

	TArray<FGameplayAbilitySpec*> FoundAbilitySpecs;
	GetActivatableGameplayAbilitySpecsByAllMatchingTags(AbilityTagToActivate.GetSingleTagContainer(), FoundAbilitySpecs);

	if (!FoundAbilitySpecs.IsEmpty())
	{
		const int32 RandomAbilityIndex = FMath::RandRange(0, FoundAbilitySpecs.Num() - 1);
		FGameplayAbilitySpec* SpecToActivate = FoundAbilitySpecs[RandomAbilityIndex];

		check(SpecToActivate);

		if (!SpecToActivate->IsActive())
		{
			return TryActivateAbility(SpecToActivate->Handle);
		}
	}

	return false;
}
float UWarriorAbilitySystemComponent::PlayMontage(UGameplayAbility* AnimatingAbility, FGameplayAbilityActivationInfo ActivationInfo, UAnimMontage* Montage, float InPlayRate, FName StartSectionName, float StartTimeSeconds)
{
	if (AnimatingAbility && AnimatingAbility->GetAssetTags().HasAny(GetAttackAbilityTags()))
	{
		bComboLinkOpen = false;
		BufferedAttackInput = FGameplayTag();
	}
	const float PlayRate = AnimatingAbility ? GetAttackMontagePlayRate(AnimatingAbility->GetAssetTags(), InPlayRate) : InPlayRate;
	return Super::PlayMontage(AnimatingAbility, ActivationInfo, Montage, PlayRate, StartSectionName, StartTimeSeconds);
}

float UWarriorAbilitySystemComponent::GetAttackMontagePlayRate(const FGameplayTagContainer& AbilityTags, float InPlayRate) const
{
	if (!AbilityTags.HasAny(GetAttackAbilityTags()))
	{
		return InPlayRate;
	}
	return InPlayRate * GetNumericAttribute(UWarriorAttributeSet::GetAttackSpeedAttribute());
}

const FGameplayTagContainer& UWarriorAbilitySystemComponent::GetAttackAbilityTags()
{
	static const FGameplayTagContainer AttackAbilityTags = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{
		WarriorGameplayTags::Player_Ability_Attack});
	return AttackAbilityTags;
}
