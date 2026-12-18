#include "Widgets/WarriorRunHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Dungeon/WarriorExtractionZone.h"
#include "EngineUtils.h"
#include "Widgets/WarriorUIHelpers.h"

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
}

void UWarriorRunHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>())
	{
		BagText->SetText(FText::Format(INVTEXT("가방 {0}"), Hero->GetHeroInventoryComponent()->GetBagItems().Num()));
	}

	float Progress = 0.f;
	for (TActorIterator<AWarriorExtractionZone> It(GetWorld()); It; ++It)
	{
		Progress = FMath::Max(Progress, It->GetProgress());
	}
	ExtractionBar->SetPercent(Progress);
	ExtractionGroup->SetVisibility(Progress > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
