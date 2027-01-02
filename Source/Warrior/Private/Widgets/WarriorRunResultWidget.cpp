#include "Widgets/WarriorRunResultWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Items/WarriorItemDisplay.h"
#include "Kismet/GameplayStatics.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorUIHelpers.h"

void UWarriorRunResultWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree, 0.6f);
	TitleText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 40);
	ItemList = Tree.ConstructWidget<UVerticalBox>();
	USizeBox* ItemBox = Tree.ConstructWidget<USizeBox>();
	ItemBox->SetWidthOverride(460.f);
	ItemBox->SetMaxDesiredHeight(440.f);
	ItemBox->SetContent(WarriorUI::MakeScrollBox(Tree, ItemList));
	Panel->AddChildToVerticalBox(TitleText)->SetHorizontalAlignment(HAlign_Center);
	Panel->AddChildToVerticalBox(ItemBox)->SetPadding(FMargin(0.f, 12.f, 0.f, 24.f));
	UHorizontalBox* Buttons = Tree.ConstructWidget<UHorizontalBox>();
	Panel->AddChildToVerticalBox(Buttons)->SetHorizontalAlignment(HAlign_Center);
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("다시 출정"), [this]()
	{
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
	}, true));
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("메인 메뉴로"), [this]()
	{
		if (const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>())
		{
			UGameplayStatics::OpenLevelBySoftObjectPtr(this, GameInstance->GetGameLevelByTag(WarriorGameplayTags::GameData_Level_MainMenuMap));
		}
	}));
}

void UWarriorRunResultWidget::Setup(bool bExtracted, TConstArrayView<FWarriorItemInstance> Items, const TMap<EWarriorPotionType, int32>& Potions)
{
	TitleText->SetText(bExtracted ? INVTEXT("탈출 성공") : INVTEXT("사망"));
	TitleText->SetColorAndOpacity(FSlateColor(bExtracted ? WarriorUI::TextColor : WarriorUI::WarningColor));

	UWidgetTree& Tree = *WidgetTree;
	ItemList->ClearChildren();
	WarriorUI::AddPadded(ItemList, WarriorUI::MakeHeader(Tree, bExtracted ? INVTEXT("가져온 것") : INVTEXT("잃은 것")));
	const int32 HealthPotions = Potions.FindRef(EWarriorPotionType::Health);
	const int32 ManaPotions = Potions.FindRef(EWarriorPotionType::Mana);
	if (Items.IsEmpty() && HealthPotions + ManaPotions == 0)
	{
		WarriorUI::AddPadded(ItemList, WarriorUI::MakeText(Tree, INVTEXT("없음"), 16, WarriorUI::DimTextColor));
	}
	for (const FWarriorItemInstance& Item : Items)
	{
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
		WarriorUI::AddPadded(Row, WarriorUI::MakeItemSlot(Tree, &Item, FVector2D(60.f)));
		UHorizontalBoxSlot* NameSlot = Row->AddChildToHorizontalBox(WarriorUI::MakeText(Tree,
			FText::Format(INVTEXT("{0} ({1})"), WarriorItemDisplay::GetItemName(Item), WarriorItemDisplay::GetRarityName(Item.Rarity)),
			18, WarriorItemDisplay::GetRarityColor(Item.Rarity)));
		NameSlot->SetVerticalAlignment(VAlign_Center);
		NameSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
		WarriorUI::AddPadded(ItemList, Row);
	}
	if (HealthPotions > 0)
	{
		WarriorUI::AddPadded(ItemList, WarriorUI::MakeText(Tree, FText::Format(INVTEXT("체력 포션 ×{0}"), HealthPotions), 18));
	}
	if (ManaPotions > 0)
	{
		WarriorUI::AddPadded(ItemList, WarriorUI::MakeText(Tree, FText::Format(INVTEXT("마나 포션 ×{0}"), ManaPotions), 18));
	}
}
