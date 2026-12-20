#include "Widgets/WarriorRunHUDWidget.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "AbilitySystem/Abilities/HeroGameplayAbility_Skill.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "WarriorGameplayTags.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Dungeon/WarriorExtractionZone.h"
#include "EngineUtils.h"
#include "Widgets/WarriorUIHelpers.h"

namespace
{
	const FMargin ResourceBarsPadding(225.f, 0.f, 0.f, 86.f);
	const FVector2D ResourceBarSize(250.f, 10.f);
}

void UWarriorRunHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);

	UWidgetTree& Tree = *WidgetTree;
	UOverlay* Root = Tree.ConstructWidget<UOverlay>();
	Tree.RootWidget = Root;
	UVerticalBox* Box = Tree.ConstructWidget<UVerticalBox>();
	UOverlaySlot* BoxSlot = Root->AddChildToOverlay(Box);
	BoxSlot->SetHorizontalAlignment(HAlign_Center);
	BoxSlot->SetVerticalAlignment(VAlign_Bottom);
	BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 60.f));

	ExtractionBar = Tree.ConstructWidget<UProgressBar>();
	ExtractionBar->SetFillColorAndOpacity(FLinearColor(0.2f, 0.9f, 0.3f));
	USizeBox* BarSize = Tree.ConstructWidget<USizeBox>();
	BarSize->SetWidthOverride(300.f);
	BarSize->SetHeightOverride(16.f);
	BarSize->SetContent(ExtractionBar);

	ExtractionGroup = Tree.ConstructWidget<UVerticalBox>();
	WarriorUI::AddPadded(ExtractionGroup, WarriorUI::MakeText(Tree, INVTEXT("탈출 중... 맞으면 끊깁니다"), 16));
	WarriorUI::AddPadded(ExtractionGroup, BarSize);
	ExtractionGroup->SetVisibility(ESlateVisibility::Collapsed);

	BagText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 18);
	WarriorUI::AddPadded(Box, ExtractionGroup);
	WarriorUI::AddPadded(Box, BagText);

	// 블루프린트 오버레이의 체력 막대 바로 아래에 맞춘 위치
	UVerticalBox* ResourceBox = Tree.ConstructWidget<UVerticalBox>();
	UOverlaySlot* ResourceSlot = Root->AddChildToOverlay(ResourceBox);
	ResourceSlot->SetHorizontalAlignment(HAlign_Left);
	ResourceSlot->SetVerticalAlignment(VAlign_Bottom);
	ResourceSlot->SetPadding(ResourceBarsPadding);
	const auto AddBar = [&Tree, ResourceBox](FLinearColor Color)
	{
		UProgressBar* Bar = Tree.ConstructWidget<UProgressBar>();
		Bar->SetFillColorAndOpacity(Color);
		USizeBox* Size = Tree.ConstructWidget<USizeBox>();
		Size->SetWidthOverride(ResourceBarSize.X);
		Size->SetHeightOverride(ResourceBarSize.Y);
		Size->SetContent(Bar);
		ResourceBox->AddChildToVerticalBox(Size)->SetPadding(FMargin(0.f, 2.f));
		return Bar;
	};
	StaminaBar = AddBar(FLinearColor(0.2f, 0.8f, 0.2f));
	ManaBar = AddBar(FLinearColor(0.2f, 0.4f, 1.f));

	UHorizontalBox* SkillRow = Tree.ConstructWidget<UHorizontalBox>();
	ResourceBox->AddChildToVerticalBox(SkillRow);
	for (TObjectPtr<UTextBlock>& SkillText : SkillCostTexts)
	{
		SkillText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14);
		SkillRow->AddChildToHorizontalBox(SkillText)->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
	}
	PotionText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14);
	ResourceBox->AddChildToVerticalBox(PotionText);
}

void UWarriorRunHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>())
	{
		const UHeroInventoryComponent* Inventory = Hero->GetHeroInventoryComponent();
		BagText->SetText(FText::Format(INVTEXT("가방 {0}"), Inventory->GetBagItems().Num()));
		PotionText->SetText(FText::Format(INVTEXT("2 체력 ×{0}   3 마나 ×{1}"),
			Inventory->GetPotionCount(EWarriorPotionType::Health), Inventory->GetPotionCount(EWarriorPotionType::Mana)));

		const UAbilitySystemComponent* ASC = Hero->GetAbilitySystemComponent();
		const auto Ratio = [ASC](const FGameplayAttribute& Current, const FGameplayAttribute& Max)
		{
			const float MaxValue = ASC->GetNumericAttribute(Max);
			return MaxValue > 0.f ? ASC->GetNumericAttribute(Current) / MaxValue : 0.f;
		};
		StaminaBar->SetPercent(Ratio(UWarriorAttributeSet::GetCurrentStaminaAttribute(), UWarriorAttributeSet::GetMaxStaminaAttribute()));
		ManaBar->SetPercent(Ratio(UWarriorAttributeSet::GetCurrentManaAttribute(), UWarriorAttributeSet::GetMaxManaAttribute()));

		const float Mana = ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute());
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			const UHeroGameplayAbility_Skill* Skill = Cast<UHeroGameplayAbility_Skill>(Spec.Ability);
			const bool bFirst = Spec.GetDynamicSpecSourceTags().HasTagExact(WarriorGameplayTags::InputTag_Skill_1);
			if (!Skill || (!bFirst && !Spec.GetDynamicSpecSourceTags().HasTagExact(WarriorGameplayTags::InputTag_Skill_2)))
			{
				continue;
			}
			UTextBlock* SkillText = SkillCostTexts[bFirst ? 0 : 1];
			SkillText->SetText(FText::Format(INVTEXT("{0} {1}"), bFirst ? INVTEXT("Q") : INVTEXT("R"), FMath::RoundToInt(Skill->GetManaCost())));
			SkillText->SetColorAndOpacity(Mana >= Skill->GetManaCost() ? FLinearColor::White : FLinearColor(0.35f, 0.35f, 0.35f));
		}
	}

	float Progress = 0.f;
	for (TActorIterator<AWarriorExtractionZone> It(GetWorld()); It; ++It)
	{
		Progress = FMath::Max(Progress, It->GetProgress());
	}
	ExtractionBar->SetPercent(Progress);
	ExtractionGroup->SetVisibility(Progress > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
