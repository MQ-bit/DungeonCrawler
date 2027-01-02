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
		/** 이 능력을 쓰거나 Seconds가 지나면 넘어간다. */
		FGameplayTag Ability;
		/** 0이면 무기를 손에 쥘 때까지 기다린다. */
		float Seconds = FWarriorControlHints::StepSeconds;
	};

	TConstArrayView<FHintStep> GetSteps()
	{
		static const FHintStep Steps[] = {
			{ INVTEXT("출구를 찾아 탈출하세요. 죽으면 가진 것을 모두 잃습니다"), FGameplayTag(), FWarriorControlHints::GoalSeconds },
			{ INVTEXT("좌클릭  무기 꺼내기"), FGameplayTag(), 0.f },
			{ INVTEXT("좌클릭  공격     길게 누르면 강공격"), WarriorGameplayTags::Player_Ability_Attack },
			{ INVTEXT("우클릭  막기"), WarriorGameplayTags::Player_Ability_Block },
			{ INVTEXT("왼쪽 Ctrl  구르기 (서서 누르면 물러나기)"), WarriorGameplayTags::Player_Ability_Roll },
			{ INVTEXT("마우스 가운데 버튼  적 고정"), WarriorGameplayTags::Player_Ability_TargetLock },
		};
		return Steps;
	}

	bool IsUsing(const AWarriorHeroCharacter& Hero, const FGameplayTag& AbilityTag)
	{
		return Hero.GetWarriorAbilitySystemComponent()->GetActivatableAbilities().ContainsByPredicate([&AbilityTag](const FGameplayAbilitySpec& Spec)
		{
			return AbilityTag.IsValid() && Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasTag(AbilityTag);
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
	const FHintStep& Current = GetSteps()[Step];
	if (Current.Seconds > 0.f ? IsUsing(Hero, Current.Ability) || ShownSeconds >= Current.Seconds : Hero.GetHeroCombatComponent()->GetHeroCurrentEquippedWeapon() != nullptr)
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
