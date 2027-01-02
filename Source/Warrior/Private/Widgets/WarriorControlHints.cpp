#include "Widgets/WarriorControlHints.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "WarriorGameplayTags.h"

namespace
{
	struct FHintStep
	{
		FText Text;
		/** 이 능력을 쓰면 넘어간다. 비어 있으면 무기를 손에 쥐면 넘어간다. */
		FGameplayTag Ability;
	};

	TConstArrayView<FHintStep> GetSteps()
	{
		static const FHintStep Steps[] = {
			{ INVTEXT("좌클릭  무기 꺼내기"), FGameplayTag() },
			{ INVTEXT("좌클릭  공격     길게 누르면 강공격"), WarriorGameplayTags::Player_Ability_Attack },
			{ INVTEXT("우클릭  막기"), WarriorGameplayTags::Player_Ability_Block },
			{ INVTEXT("왼쪽 Ctrl  구르기 (서서 누르면 물러나기)"), WarriorGameplayTags::Player_Ability_Roll },
		};
		return Steps;
	}

	bool IsUsing(const AWarriorHeroCharacter& Hero, const FGameplayTag& AbilityTag)
	{
		return Hero.GetWarriorAbilitySystemComponent()->GetActivatableAbilities().ContainsByPredicate([&AbilityTag](const FGameplayAbilitySpec& Spec)
		{
			return Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasTag(AbilityTag);
		});
	}
}

void FWarriorControlHints::Update(const AWarriorHeroCharacter& Hero, float DeltaSeconds)
{
	if (IsFinished())
	{
		return;
	}
	ShownSeconds += DeltaSeconds;
	const FGameplayTag& Ability = GetSteps()[Step].Ability;
	if (Ability.IsValid() ? IsUsing(Hero, Ability) || ShownSeconds >= StepSeconds : Hero.GetHeroCombatComponent()->GetHeroCurrentEquippedWeapon() != nullptr)
	{
		++Step;
		ShownSeconds = 0.f;
	}
}

FText FWarriorControlHints::GetText() const
{
	return IsFinished() ? FText::GetEmpty() : GetSteps()[Step].Text;
}

bool FWarriorControlHints::IsFinished() const
{
	return Step >= GetSteps().Num();
}
