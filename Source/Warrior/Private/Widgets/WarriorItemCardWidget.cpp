#include "Widgets/WarriorItemCardWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Controllers/WarriorHeroController.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemDisplay.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorUIHelpers.h"

void UWarriorItemCardWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree);
	NameText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 22);
	StatsText = WarriorUI::MakeText(Tree, FText::GetEmpty());
	EquippedText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, FLinearColor(0.7f, 0.7f, 0.7f));
	MessageText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, FLinearColor(1.f, 0.35f, 0.35f));

	UHorizontalBox* Buttons = Tree.ConstructWidget<UHorizontalBox>();
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("입기"), [this]()
	{
		const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
		AWarriorItemPickup* Target = GetPickupOrClose();
		if (!Hero || !Target)
		{
			return;
		}
		if (Hero->GetHeroInventoryComponent()->EquipFromPickup(Target))
		{
			Close();
		}
		else
		{
			MessageText->SetText(INVTEXT("지금은 입을 수 없습니다"));
		}
	}));
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("가방에 넣기"), [this]()
	{
		const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
		if (AWarriorItemPickup* Target = GetPickupOrClose(); Hero && Target)
		{
			Hero->GetHeroInventoryComponent()->TakePickupToBag(Target);
			Close();
		}
	}));
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("닫기"), [this]() { Close(); }));

	for (UWidget* Child : TArray<UWidget*>{ NameText, StatsText, EquippedText, Buttons, MessageText })
	{
		WarriorUI::AddPadded(Panel, Child);
	}
}

void UWarriorItemCardWidget::Setup(AWarriorItemPickup* InPickup)
{
	Pickup = InPickup;
	if (!InPickup)
	{
		return;
	}

	const FWarriorItemInstance& Item = InPickup->GetItem();
	NameText->SetText(FText::Format(INVTEXT("{0} ({1})"), WarriorItemDisplay::GetItemName(Item), WarriorItemDisplay::GetRarityName(Item.Rarity)));
	NameText->SetColorAndOpacity(FSlateColor(WarriorItemDisplay::GetRarityColor(Item.Rarity)));
	StatsText->SetText(WarriorItemDisplay::DescribeStats(Item));

	const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
	const FWarriorItemInstance* Worn = Hero && Definition ? Hero->GetHeroEquipmentComponent()->FindEquippedItem(Definition->SlotTag) : nullptr;
	EquippedText->SetText(Worn
		? FText::Format(INVTEXT("입은 장비: {0}\n{1}"), WarriorItemDisplay::GetItemName(*Worn), WarriorItemDisplay::DescribeStats(*Worn))
		: INVTEXT("입은 장비: 없음"));
}

FReply UWarriorItemCardWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (WarriorUI::IsCloseKey(InKeyEvent))
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

AWarriorItemPickup* UWarriorItemCardWidget::GetPickupOrClose()
{
	AWarriorItemPickup* Target = Pickup.Get();
	if (!IsValid(Target))
	{
		Close();
		return nullptr;
	}
	return Target;
}

void UWarriorItemCardWidget::Close()
{
	if (AWarriorHeroController* Controller = GetOwningPlayer<AWarriorHeroController>())
	{
		Controller->CloseGameplayScreen();
	}
}
