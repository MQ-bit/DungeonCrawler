#include "Components/Stamina/HeroStaminaComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "AbilitySystem/WarriorStaminaMath.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "WarriorGameplayTags.h"

namespace
{
	constexpr float WarCryRegenScale = 1.5f;
}

UHeroStaminaComponent::UHeroStaminaComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	bWantsInitializeComponent = true;
}

void UHeroStaminaComponent::InitializeComponent()
{
	Super::InitializeComponent();

	if (UAbilitySystemComponent* ASC = GetASC())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UWarriorAttributeSet::GetCurrentStaminaAttribute())
			.AddUObject(this, &ThisClass::OnStaminaChanged);
	}
}

UAbilitySystemComponent* UHeroStaminaComponent::GetASC() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}

void UHeroStaminaComponent::SetSprintHeld(bool bHeld)
{
	bSprintHeld = bHeld;
}

bool UHeroStaminaComponent::IsSlowed() const
{
	const UAbilitySystemComponent* ASC = GetASC();
	return ASC && (ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Blocking)
		|| ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Drinking));
}

bool UHeroStaminaComponent::IsSprinting() const
{
	const UAbilitySystemComponent* ASC = GetASC();
	// 구르기·돌진은 루트 모션으로 빨리 움직이지만 달리기가 아니다
	if (!bSprintHeld || bExhausted || !ASC || IsSlowed() || GetOwner()->GetVelocity().Size2D() <= 10.f
		|| ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Rolling) || ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Charging))
	{
		return false;
	}
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasTag(WarriorGameplayTags::Player_Ability_Attack))
		{
			return false;
		}
	}
	return true;
}

void UHeroStaminaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UAbilitySystemComponent* ASC = GetASC();
	AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(GetOwner());
	if (!ASC || !Hero)
	{
		return;
	}

	const EWarriorEquipLoad Load = Hero->GetHeroCombatComponent()->GetEquipLoad();
	SecondsSinceSpent += DeltaTime;
	const bool bSprinting = IsSprinting();
	const float Current = ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentStaminaAttribute());
	const float Next = WarriorStaminaMath::Step(Current, ASC->GetNumericAttribute(UWarriorAttributeSet::GetMaxStaminaAttribute()),
		DeltaTime, SecondsSinceSpent, bSprinting, IsSlowed(), ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_WarCry) ? WarCryRegenScale : 1.f,
		WarriorEquipLoad::GetSprintDrainPerSecond(Load));
	if (Next != Current)
	{
		ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentStaminaAttribute(), Next);
	}
	if (bSprinting && Next <= 0.f)
	{
		bExhausted = true;
	}

	const bool bNowSprinting = IsSprinting();
	const bool bNowSlowed = IsSlowed();
	if (bNowSprinting != bWasSprinting || bNowSlowed != bWasSlowed || Load != LastLoad)
	{
		bWasSprinting = bNowSprinting;
		bWasSlowed = bNowSlowed;
		LastLoad = Load;
		Hero->RefreshMaxWalkSpeed();
	}
}

void UHeroStaminaComponent::OnStaminaChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue < Data.OldValue)
	{
		SecondsSinceSpent = 0.f;
	}
	if (Data.NewValue >= WarriorStaminaMath::SprintRestartThreshold)
	{
		bExhausted = false;
	}
}
