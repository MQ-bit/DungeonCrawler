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
#include "Items/WarriorEquipLoad.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UI/HeroUIComponent.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Dungeon/WarriorExtractionZone.h"
#include "EngineUtils.h"
#include "Widgets/WarriorUIHelpers.h"

namespace
{
	// 블루프린트 오버레이(WBP_HeroOverlay)의 무기 칸, 체력 막대, 기술 칸 배치에 맞춘 값
	const FMargin ResourceBarsPadding(204.f, 0.f, 0.f, 60.f);
	const FVector2D ResourceBarSize(300.f, 22.f);
	const FMargin SkillCostPadding(524.f, 0.f, 0.f, 80.f);
	constexpr float SkillSlotSize = 80.f;
	constexpr float SkillSlotGap = 12.f;

	/** 판 없이 배경 위에 바로 쓰는 글자라 밝은 바닥에서도 읽히게 그림자를 넣는다. */
	UTextBlock* MakeHUDText(UWidgetTree& Tree)
	{
		UTextBlock* Text = WarriorUI::MakeText(Tree, FText::GetEmpty(), 15, FLinearColor(0.80f, 0.72f, 0.56f));
		Text->SetShadowOffset(FVector2D(1.f, 1.f));
		Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
		return Text;
	}
}

void UWarriorRunHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);

	UWidgetTree& Tree = *WidgetTree;
	UOverlay* Root = Tree.ConstructWidget<UOverlay>();
	Tree.RootWidget = Root;

	ExtractionGroup = Tree.ConstructWidget<UVerticalBox>();
	ExtractionGroup->AddChildToVerticalBox(WarriorUI::MakeText(Tree, INVTEXT("탈출 중... 맞으면 끊깁니다")))->SetHorizontalAlignment(HAlign_Center);
	ExtractionBar = WarriorUI::AddBar(Tree, *ExtractionGroup, WarriorUI::ExtractionColor, FVector2D(420.f, 24.f));
	ExtractionGroup->SetVisibility(ESlateVisibility::Collapsed);
	UOverlaySlot* ExtractionSlot = Root->AddChildToOverlay(ExtractionGroup);
	ExtractionSlot->SetHorizontalAlignment(HAlign_Center);
	ExtractionSlot->SetVerticalAlignment(VAlign_Bottom);
	ExtractionSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 220.f));

	const auto AddBottomLeft = [Root](UWidget* Child, const FMargin& ScreenPadding)
	{
		UOverlaySlot* ChildSlot = Root->AddChildToOverlay(Child);
		ChildSlot->SetHorizontalAlignment(HAlign_Left);
		ChildSlot->SetVerticalAlignment(VAlign_Bottom);
		ChildSlot->SetPadding(ScreenPadding);
	};

	UVerticalBox* ResourceBox = Tree.ConstructWidget<UVerticalBox>();
	AddBottomLeft(ResourceBox, ResourceBarsPadding);
	StaminaBar = WarriorUI::AddBar(Tree, *ResourceBox, WarriorUI::StaminaColor, ResourceBarSize);
	ManaBar = WarriorUI::AddBar(Tree, *ResourceBox, WarriorUI::ManaColor, ResourceBarSize);
	BeltText = MakeHUDText(Tree);
	ResourceBox->AddChildToVerticalBox(BeltText)->SetPadding(FMargin(2.f, 8.f, 0.f, 0.f));

	UHorizontalBox* SkillRow = Tree.ConstructWidget<UHorizontalBox>();
	AddBottomLeft(SkillRow, SkillCostPadding);
	for (TObjectPtr<UTextBlock>& SkillText : SkillCostTexts)
	{
		SkillText = MakeHUDText(Tree);
		SkillText->SetJustification(ETextJustify::Center);
		USizeBox* SkillBox = Tree.ConstructWidget<USizeBox>();
		SkillBox->SetWidthOverride(SkillSlotSize);
		SkillBox->SetContent(SkillText);
		SkillRow->AddChildToHorizontalBox(SkillBox)->SetPadding(FMargin(0.f, 0.f, SkillSlotGap, 0.f));
	}
}

void UWarriorRunHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>())
	{
		const UHeroInventoryComponent* Inventory = Hero->GetHeroInventoryComponent();
		BeltText->SetText(FText::Format(INVTEXT("2 체력 ×{0}   3 마나 ×{1}   Tab 가방 {2}/{3}   무게 {4}%"), Inventory->GetPotionCount(EWarriorPotionType::Health),
			Inventory->GetPotionCount(EWarriorPotionType::Mana), Inventory->GetUsedBagCells(),
			UHeroInventoryComponent::BagColumns * UHeroInventoryComponent::BagRows, WarriorEquipLoad::GetPercent(Inventory->GetCarriedWeight())));

		const UAbilitySystemComponent* ASC = Hero->GetAbilitySystemComponent();
		const auto Ratio = [ASC](const FGameplayAttribute& Current, const FGameplayAttribute& Max)
		{
			const float MaxValue = ASC->GetNumericAttribute(Max);
			return MaxValue > 0.f ? ASC->GetNumericAttribute(Current) / MaxValue : 0.f;
		};
		StaminaBar->SetPercent(Ratio(UWarriorAttributeSet::GetCurrentStaminaAttribute(), UWarriorAttributeSet::GetMaxStaminaAttribute()));
		ManaBar->SetPercent(Ratio(UWarriorAttributeSet::GetCurrentManaAttribute(), UWarriorAttributeSet::GetMaxManaAttribute()));

		const float Mana = ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute());
		// Q에는 방패 돌진과 무기 기술이 함께 있다. 지금 장비로 쓸 수 있는 쪽을 보여 준다
		const UHeroGameplayAbility_Skill* Skills[2] = {};
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			const UHeroGameplayAbility_Skill* Skill = Cast<UHeroGameplayAbility_Skill>(Spec.Ability);
			const bool bFirst = Spec.GetDynamicSpecSourceTags().HasTagExact(WarriorGameplayTags::InputTag_Skill_1);
			if (!Skill || (!bFirst && !Spec.GetDynamicSpecSourceTags().HasTagExact(WarriorGameplayTags::InputTag_Skill_2)))
			{
				continue;
			}
			const UHeroGameplayAbility_Skill*& Shown = Skills[bFirst ? 0 : 1];
			if (!Shown || Skill->HasRequiredEquipment(*Hero))
			{
				Shown = Skill;
			}
		}
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const UHeroGameplayAbility_Skill* Skill = Skills[Index];
			if (!Skill)
			{
				continue;
			}
			SkillCostTexts[Index]->SetText(FText::Format(INVTEXT("{0} {1}"), Index == 0 ? INVTEXT("Q") : INVTEXT("R"), FMath::RoundToInt(Skill->GetManaCost())));
			SkillCostTexts[Index]->SetColorAndOpacity(Mana >= Skill->GetManaCost() && Skill->HasRequiredEquipment(*Hero) ? FLinearColor(0.80f, 0.72f, 0.56f) : WarriorUI::WarningColor);
			if (ShownSkills[Index] != Skill)
			{
				ShownSkills[Index] = Skill;
				Hero->GetHeroUIComponent()->OnAbilityIconSlotUpdated.Broadcast(Index == 0 ? WarriorGameplayTags::InputTag_Skill_1 : WarriorGameplayTags::InputTag_Skill_2, Skill->GetSkillIcon());
			}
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
