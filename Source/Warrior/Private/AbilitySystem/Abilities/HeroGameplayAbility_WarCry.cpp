#include "AbilitySystem/Abilities/HeroGameplayAbility_WarCry.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "EngineUtils.h"
#include "NiagaraFunctionLibrary.h"
#include "WarriorFunctionLibrary.h"
#include "WarriorGameplayTags.h"

namespace
{
	constexpr float FlinchSeconds = 1.5f;
	constexpr float BuffSeconds = 8.f;
	constexpr float AttackPowerMultiplier = 1.2f;
}

UHeroGameplayAbility_WarCry::UHeroGameplayAbility_WarCry()
{
	ManaCost = 40.f;
	CooldownSeconds = 30.f;
	CooldownTag = WarriorGameplayTags::Player_Cooldown_Skill_WarCry;
	SetAssetTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Skill_WarCry));
}

int32 UHeroGameplayAbility_WarCry::ApplyWarCry(AWarriorHeroCharacter* Hero, float InRadius)
{
	int32 FlinchedCount = 0;
	for (TActorIterator<AWarriorEnemyCharacter> It(Hero->GetWorld()); It; ++It)
	{
		UAbilitySystemComponent* EnemyASC = It->GetAbilitySystemComponent();
		if (!EnemyASC || EnemyASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead)
			|| FVector::Dist(It->GetActorLocation(), Hero->GetActorLocation()) > InRadius)
		{
			continue;
		}
		UWarriorFunctionLibrary::ApplyTimedStatus(*EnemyASC, WarriorGameplayTags::Enemy_Status_Staggered, FlinchSeconds);
		FGameplayEventData Data;
		Data.Instigator = Hero;
		Data.Target = *It;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(*It, WarriorGameplayTags::Shared_Event_HitReact, Data);
		++FlinchedCount;
	}

	UGameplayEffect* Buff = UWarriorFunctionLibrary::MakeTimedStatusEffect(WarriorGameplayTags::Player_Status_WarCry, BuffSeconds);
	FGameplayModifierInfo& Modifier = Buff->Modifiers.AddDefaulted_GetRef();
	Modifier.Attribute = UWarriorAttributeSet::GetAttackPowerAttribute();
	Modifier.ModifierOp = EGameplayModOp::MultiplyAdditive;
	Modifier.ModifierMagnitude = FScalableFloat(AttackPowerMultiplier);
	UAbilitySystemComponent* ASC = Hero->GetAbilitySystemComponent();
	ASC->ApplyGameplayEffectToSelf(Buff, 1.f, ASC->MakeEffectContext());
	return FlinchedCount;
}

void UHeroGameplayAbility_WarCry::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitSkill())
	{
		return;
	}
	UAbilityTask_WaitGameplayEvent* WaitShout = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, WarriorGameplayTags::Player_Event_ActivateRage, nullptr, true);
	WaitShout->EventReceived.AddDynamic(this, &ThisClass::OnShout);
	WaitShout->ReadyForActivation();
	PlayMontageThenEnd();
}

void UHeroGameplayAbility_WarCry::OnShout(FGameplayEventData Payload)
{
	AWarriorHeroCharacter* Hero = GetHeroCharacterFromActorInfo();
	ApplyWarCry(Hero, Radius);
	if (SkillEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(Hero, SkillEffect, Hero->GetActorLocation() - FVector(0.f, 0.f, Hero->GetSimpleCollisionHalfHeight()));
	}
}
