#include "Widgets/WarriorItemCardWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Controllers/WarriorHeroController.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorUIHelpers.h"

void UWarriorItemCardWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree);
	IconBox = Tree.ConstructWidget<USizeBox>();
	Details = Tree.ConstructWidget<UVerticalBox>();
	MessageText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, WarriorUI::WarningColor);

	USizeBox* DetailsBox = Tree.ConstructWidget<USizeBox>();
	DetailsBox->SetWidthOverride(280.f);
	DetailsBox->SetContent(Details);
	UHorizontalBox* Body = Tree.ConstructWidget<UHorizontalBox>();
	Body->AddChildToHorizontalBox(IconBox)->SetVerticalAlignment(VAlign_Top);
	Body->AddChildToHorizontalBox(DetailsBox)->SetPadding(FMargin(24.f, 0.f, 0.f, 0.f));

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
			if (Hero->GetHeroInventoryComponent()->TakePickupToBag(Target))
			{
				Close();
			}
			else
			{
				MessageText->SetText(INVTEXT("가방에 자리가 없습니다"));
			}
		}
	}));
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("닫기"), [this]() { Close(); }));

	WarriorUI::AddPadded(Panel, Body);
	Panel->AddChildToVerticalBox(Buttons)->SetPadding(FMargin(-4.f, 12.f, 0.f, 4.f));
	WarriorUI::AddPadded(Panel, MessageText);
}

void UWarriorItemCardWidget::Setup(AWarriorItemPickup* InPickup)
{
	Pickup = InPickup;
	if (!InPickup)
	{
		return;
	}

	const FWarriorItemInstance& Item = InPickup->GetItem();
	const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
	const FWarriorItemInstance* Worn = Hero && Definition ? Hero->GetHeroEquipmentComponent()->FindEquippedItem(Definition->SlotTag) : nullptr;
	IconBox->SetContent(WarriorUI::MakeItemSlot(*WidgetTree, &Item, FVector2D(160.f)));
	Details->ClearChildren();
	WarriorUI::AddItemDetails(*WidgetTree, *Details, Item, true, Worn);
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
