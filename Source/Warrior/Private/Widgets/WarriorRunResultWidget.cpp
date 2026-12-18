#include "Widgets/WarriorRunResultWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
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
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree);
	TitleText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 30);
	ItemList = Tree.ConstructWidget<UVerticalBox>();
	WarriorUI::AddPadded(Panel, TitleText);
	WarriorUI::AddPadded(Panel, ItemList);
	WarriorUI::AddPadded(Panel, WarriorUI::MakeButton(Tree, INVTEXT("메인 메뉴로"), [this]()
	{
		if (const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>())
		{
			UGameplayStatics::OpenLevelBySoftObjectPtr(this, GameInstance->GetGameLevelByTag(WarriorGameplayTags::GameData_Level_MainMenuMap));
		}
	}));
}

void UWarriorRunResultWidget::Setup(bool bExtracted, TConstArrayView<FWarriorItemInstance> Items)
{
	TitleText->SetText(bExtracted ? INVTEXT("탈출 성공") : INVTEXT("사망"));
	TitleText->SetColorAndOpacity(FSlateColor(bExtracted ? FLinearColor(0.3f, 1.f, 0.4f) : FLinearColor(1.f, 0.3f, 0.3f)));

	UWidgetTree& Tree = *WidgetTree;
	ItemList->ClearChildren();
	WarriorUI::AddPadded(ItemList, WarriorUI::MakeText(Tree, bExtracted ? INVTEXT("가져온 것") : INVTEXT("잃은 것"), 20));
	if (Items.IsEmpty())
	{
		WarriorUI::AddPadded(ItemList, WarriorUI::MakeText(Tree, INVTEXT("없음"), 16, FLinearColor(0.6f, 0.6f, 0.6f)));
	}
	for (const FWarriorItemInstance& Item : Items)
	{
		WarriorUI::AddPadded(ItemList, WarriorUI::MakeText(Tree,
			FText::Format(INVTEXT("{0} ({1})"), WarriorItemDisplay::GetItemName(Item), WarriorItemDisplay::GetRarityName(Item.Rarity)),
			16, WarriorItemDisplay::GetRarityColor(Item.Rarity)));
	}
}
