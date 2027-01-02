// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_Skill.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/Stamina/HeroStaminaComponent.h"
#include "WarriorGameplayTags.h"

namespace
{
	const FGameplayTagContainer& GetAttackOrRollTags()
	{
		static const FGameplayTagContainer Tags = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{
			WarriorGameplayTags::Player_Ability_Attack, WarriorGameplayTags::Player_Ability_Roll });
		return Tags;
	}
}

void UWarriorAbilitySystemComponent::OnAbilityInputPressed(const FGameplayTag& InInputTag)
{
	if (!InInputTag.IsValid())
	{
		return;
	}
	if (InInputTag.MatchesTag(WarriorGameplayTags::InputTag_MustBeHeld))
	{
		HeldInput = InInputTag;
		HeldInputTime = GetWorld()->GetTimeSeconds();
		if (IsSwingCommitted())
		{
			// 누르고 있으면 때린 뒤에 TryReactivateHeldAbility가 켠다
			return;
		}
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
				const bool bAttack = AbilitySpec.Ability->GetAssetTags().HasAny(GetAttackAbilityTags());
				if (bAttack && !IsAttackReady(AbilitySpec))
				{
					continue;
				}
				const bool bRoll = AbilitySpec.Ability->GetAssetTags().HasTag(WarriorGameplayTags::Player_Ability_Roll);
				const FGameplayAbilitySpec* Interrupted = bAttack ? FindActiveAbility(GetAttackOrRollTags()) : nullptr;
				if (Interrupted ? !bComboLinkOpen : bRoll && IsSwingCommitted())
				{
					BufferedInput = InInputTag;
					// 강공격 입력은 누르고 있는 동안 한 번만 오므로, 뗄 때까지는 잊지 않는다
					BufferedInputTime = TNumericLimits<double>::Max();
					return;
				}
				if (bAttack)
				{
					const bool bRolling = Interrupted && Interrupted->Ability->GetAssetTags().HasTag(WarriorGameplayTags::Player_Ability_Roll);
					const UHeroStaminaComponent* Stamina = GetAvatarActor()->FindComponentByClass<UHeroStaminaComponent>();
					MoveAttack = bRolling ? EWarriorMoveAttack::Roll
						: Stamina && Stamina->IsSprinting() ? EWarriorMoveAttack::Sprint : EWarriorMoveAttack::None;
				}
				if (Interrupted)
				{
					CancelAbilityHandle(Interrupted->Handle);
				}
				TryActivateAbility(AbilitySpec.Handle);
			}
	}
}

void UWarriorAbilitySystemComponent::OpenComboLink()
{
	bComboLinkOpen = true;
	ReplayBufferedInput();
}

void UWarriorAbilitySystemComponent::OpenRecoveryCancel()
{
	bRecoveryCancelOpen = true;
	// 받아 둔 공격은 이음 지점까지 기다린다
	if (BufferedInput == WarriorGameplayTags::InputTag_Roll)
	{
		ReplayBufferedInput();
	}
}

void UWarriorAbilitySystemComponent::ReplayBufferedInput()
{
	if (BufferedInput.IsValid() && GetWorld()->TimeSince(BufferedInputTime) <= ComboInputBufferSeconds)
	{
		OnAbilityInputPressed(BufferedInput);
	}
}

bool UWarriorAbilitySystemComponent::TryReactivateHeldAbility()
{
	static const FGameplayTagContainer WeaponSwapTags = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{
		WarriorGameplayTags::Player_Ability_Equip_Axe, WarriorGameplayTags::Player_Ability_Unequip_Axe });
	if (!HeldInput.IsValid() || HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead) || IsSwingCommitted() || FindActiveAbility(WeaponSwapTags))
	{
		return false;
	}
	const FGameplayAbilitySpec* Held = GetActivatableAbilities().FindByPredicate([this](const FGameplayAbilitySpec& Spec)
	{
		return Spec.GetDynamicSpecSourceTags().HasTagExact(HeldInput);
	});
	return Held && !Held->IsActive() && TryActivateAbility(Held->Handle);
}

void UWarriorAbilitySystemComponent::NotifyAbilityActivated(const FGameplayAbilitySpecHandle Handle, UGameplayAbility* Ability)
{
	Super::NotifyAbilityActivated(Handle, Ability);
	if (Ability->GetAssetTags().HasAny(GetAttackOrRollTags()))
	{
		bComboLinkOpen = false;
		bRecoveryCancelOpen = false;
		BufferedInput = FGameplayTag();
	}
}

const FGameplayAbilitySpec* UWarriorAbilitySystemComponent::FindActiveAbility(const FGameplayTagContainer& AssetTags) const
{
	return GetActivatableAbilities().FindByPredicate([&AssetTags](const FGameplayAbilitySpec& Spec)
	{
		return Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasAny(AssetTags);
	});
}

bool UWarriorAbilitySystemComponent::IsAttackReady(const FGameplayAbilitySpec& Spec) const
{
	const UHeroGameplayAbility_Skill* Skill = Cast<UHeroGameplayAbility_Skill>(Spec.Ability);
	const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(GetAvatarActor());
	return !Skill || (Hero && Hero->GetHeroCombatComponent()->GetHeroCurrentEquippedWeapon() && Skill->HasRequiredEquipment(*Hero) && Skill->CheckCost(Spec.Handle, AbilityActorInfo.Get())
		&& Skill->CheckCooldown(Spec.Handle, AbilityActorInfo.Get()));
}

void UWarriorAbilitySystemComponent::OnAbilityInputReleased(const FGameplayTag& InInputTag)
{
	if (InInputTag.IsValid() && InInputTag == BufferedInput && InInputTag != WarriorGameplayTags::InputTag_Roll)
	{
		BufferedInputTime = GetWorld()->GetTimeSeconds();
	}
	if (InInputTag == HeldInput)
	{
		HeldInput = FGameplayTag();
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
	// 무기와 함께 입력 매핑이 빠지면 버튼을 뗀 이벤트가 오지 않을 수 있다
	HeldInput = FGameplayTag();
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
