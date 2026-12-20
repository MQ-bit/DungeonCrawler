#include "AbilitySystem/Abilities/HeroGameplayAbility_Skill.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/GE_HeroSkillCooldown.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Components/UI/HeroUIComponent.h"
#include "Interfaces/PawnUIInterface.h"
#include "WarriorGameplayTags.h"

UHeroGameplayAbility_Skill::UHeroGameplayAbility_Skill()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_GuardBroken);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Rolling);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Blocking);
	ActivationBlockedTags.AddTag(WarriorGameplayTags::Player_Status_Drinking);
}

bool UHeroGameplayAbility_Skill::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	const UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	return ASC && ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute()) >= ManaCost
		&& Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags);
}

void UHeroGameplayAbility_Skill::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	ActorInfo->AbilitySystemComponent->ApplyModToAttribute(UWarriorAttributeSet::GetCurrentManaAttribute(), EGameplayModOp::AddBase, -ManaCost);
}

const FGameplayTagContainer* UHeroGameplayAbility_Skill::GetCooldownTags() const
{
	CooldownTags.Reset();
	if (CooldownTag.IsValid())
	{
		CooldownTags.AddTag(CooldownTag);
	}
	return &CooldownTags;
}

void UHeroGameplayAbility_Skill::ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	if (CooldownSeconds <= 0.f || !CooldownTag.IsValid())
	{
		return;
	}
	// 쿨다운 태그는 사양에 붙인다. 태그 없는 효과를 CooldownGameplayEffectClass에 두면 에셋 검사가 오류를 낸다.
	const FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UGE_HeroSkillCooldown::StaticClass(), GetAbilityLevel(Handle, ActorInfo));
	Spec.Data->SetSetByCallerMagnitude(WarriorGameplayTags::Shared_SetByCaller_Duration, CooldownSeconds);
	Spec.Data->DynamicGrantedTags.AddTag(CooldownTag);
	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
}

void UHeroGameplayAbility_Skill::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	// 시작 데이터가 오버레이를 그리는 능력을 먼저 켜므로 여기서 알리면 아이콘 칸이 받는다
	const IPawnUIInterface* PawnUI = Cast<IPawnUIInterface>(ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr);
	if (UHeroUIComponent* HeroUI = PawnUI ? PawnUI->GetHeroUIComponent() : nullptr; HeroUI && !SkillIcon.IsNull())
	{
		HeroUI->OnAbilityIconSlotUpdated.Broadcast(FindInputTag(Spec), SkillIcon);
	}
}

bool UHeroGameplayAbility_Skill::CommitSkill()
{
	if (!CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return false;
	}
	float TotalCooldown = 0.f;
	float RemainingCooldown = 0.f;
	UHeroUIComponent* HeroUI = GetHeroUIComponentFromActorInfo();
	if (HeroUI && GetAbilityRemainingCooldownByTag(CooldownTag, TotalCooldown, RemainingCooldown))
	{
		HeroUI->OnAbilityCooldownBegin.Broadcast(FindInputTag(*GetCurrentAbilitySpec()), TotalCooldown, RemainingCooldown);
	}
	return true;
}

void UHeroGameplayAbility_Skill::PlayMontageThenEnd()
{
	if (!SkillMontage)
	{
		OnMontageEnded();
		return;
	}
	UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(this, NAME_None, SkillMontage);
	Task->OnCompleted.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->OnCancelled.AddDynamic(this, &ThisClass::OnMontageEnded);
	Task->ReadyForActivation();
}

void UHeroGameplayAbility_Skill::OnMontageEnded()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

FGameplayTag UHeroGameplayAbility_Skill::FindInputTag(const FGameplayAbilitySpec& Spec) const
{
	for (const FGameplayTag& Tag : Spec.GetDynamicSpecSourceTags())
	{
		if (Tag.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("InputTag"))))
		{
			return Tag;
		}
	}
	return FGameplayTag();
}
