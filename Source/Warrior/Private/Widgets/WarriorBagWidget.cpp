#include "Widgets/WarriorBagWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Controllers/WarriorHeroController.h"
#include "Items/WarriorItemDisplay.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorUIHelpers.h"

void UWarriorBagWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree);
	EquippedList = Tree.ConstructWidget<UVerticalBox>();
	BagList = Tree.ConstructWidget<UVerticalBox>();
	MessageText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, FLinearColor(1.f, 0.35f, 0.35f));

	// 가방은 줄 수에 제한이 없어서, 높이를 묶지 않으면 아래 줄과 안내 문구가 화면 밖으로 잘린다
	UScrollBox* BagScroll = Tree.ConstructWidget<UScrollBox>();
	BagScroll->AddChild(BagList);
	USizeBox* BagBox = Tree.ConstructWidget<USizeBox>();
	BagBox->SetMaxDesiredHeight(360.f);
	BagBox->SetContent(BagScroll);

	WarriorUI::AddPadded(Panel, WarriorUI::MakeText(Tree, INVTEXT("입은 장비"), 20));
	WarriorUI::AddPadded(Panel, EquippedList);
	WarriorUI::AddPadded(Panel, WarriorUI::MakeText(Tree, INVTEXT("가방"), 20));
	WarriorUI::AddPadded(Panel, BagBox);
	WarriorUI::AddPadded(Panel, MessageText);
	WarriorUI::AddPadded(Panel, WarriorUI::MakeText(Tree, INVTEXT("Tab: 닫기"), 12, FLinearColor(0.6f, 0.6f, 0.6f)));
}

void UWarriorBagWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UHeroInventoryComponent* Inventory = GetInventory())
	{
		InventoryChangedHandle = Inventory->OnInventoryChanged.AddUObject(this, &ThisClass::Rebuild);
	}
	Rebuild();
}

void UWarriorBagWidget::NativeDestruct()
{
	if (UHeroInventoryComponent* Inventory = GetInventory())
	{
		Inventory->OnInventoryChanged.Remove(InventoryChangedHandle);
	}
	Super::NativeDestruct();
}

FReply UWarriorBagWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (WarriorUI::IsCloseKey(InKeyEvent))
	{
		if (AWarriorHeroController* Controller = GetOwningPlayer<AWarriorHeroController>())
		{
			Controller->CloseGameplayScreen();
		}
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UWarriorBagWidget::Rebuild()
{
	MessageText->SetText(FText::GetEmpty());
	EquippedList->ClearChildren();
	BagList->ClearChildren();

	const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
	if (!Hero)
	{
		return;
	}
	UWidgetTree& Tree = *WidgetTree;
	const FLinearColor Gray(0.6f, 0.6f, 0.6f);

	const UHeroEquipmentComponent* Equipment = Hero->GetHeroEquipmentComponent();
	for (const FGameplayTag& SlotTag : { WarriorGameplayTags::Item_Slot_Head.GetTag(), WarriorGameplayTags::Item_Slot_Chest.GetTag(),
		WarriorGameplayTags::Item_Slot_Legs.GetTag(), WarriorGameplayTags::Item_Slot_Shield.GetTag(), WarriorGameplayTags::Item_Slot_Weapon.GetTag() })
	{
		const FWarriorItemInstance* Worn = Equipment->FindEquippedItem(SlotTag);
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
		WarriorUI::AddPadded(Row, WarriorUI::MakeText(Tree,
			FText::Format(INVTEXT("{0}: {1}"), WarriorItemDisplay::GetSlotName(SlotTag), Worn ? WarriorItemDisplay::GetItemName(*Worn) : INVTEXT("없음")),
			16, Worn ? WarriorItemDisplay::GetRarityColor(Worn->Rarity) : Gray));
		if (Worn)
		{
			WarriorUI::AddPadded(Row, WarriorUI::MakeText(Tree, WarriorItemDisplay::DescribeStats(*Worn), 12, Gray));
		}
		// 무기와 방패 칸은 비울 수 없어서 가방의 다른 것을 입어 바꾼다.
		if (Worn && SlotTag != WarriorGameplayTags::Item_Slot_Weapon && SlotTag != WarriorGameplayTags::Item_Slot_Shield)
		{
			WarriorUI::AddPadded(Row, WarriorUI::MakeButton(Tree, INVTEXT("벗기"), [this, SlotTag]()
			{
				if (UHeroInventoryComponent* Inventory = GetInventory())
				{
					Inventory->UnequipToBag(SlotTag);
				}
			}));
		}
		WarriorUI::AddPadded(EquippedList, Row);
	}

	const TArray<FWarriorItemInstance>& BagItems = Hero->GetHeroInventoryComponent()->GetBagItems();
	if (BagItems.IsEmpty())
	{
		WarriorUI::AddPadded(BagList, WarriorUI::MakeText(Tree, INVTEXT("비어 있음"), 16, Gray));
	}
	for (const FWarriorItemInstance& Item : BagItems)
	{
		const FGuid ItemId = Item.InstanceId;
		UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
		WarriorUI::AddPadded(Row, WarriorUI::MakeText(Tree,
			FText::Format(INVTEXT("{0} ({1})"), WarriorItemDisplay::GetItemName(Item), WarriorItemDisplay::GetRarityName(Item.Rarity)),
			16, WarriorItemDisplay::GetRarityColor(Item.Rarity)));
		WarriorUI::AddPadded(Row, WarriorUI::MakeText(Tree, WarriorItemDisplay::DescribeStats(Item), 12, Gray));
		WarriorUI::AddPadded(Row, WarriorUI::MakeButton(Tree, INVTEXT("입기"), [this, ItemId]()
		{
			UHeroInventoryComponent* Inventory = GetInventory();
			if (Inventory && !Inventory->EquipFromBag(ItemId))
			{
				MessageText->SetText(INVTEXT("지금은 입을 수 없습니다"));
			}
		}));
		WarriorUI::AddPadded(Row, WarriorUI::MakeButton(Tree, INVTEXT("버리기"), [this, ItemId]()
		{
			if (UHeroInventoryComponent* Inventory = GetInventory())
			{
				Inventory->DropFromBag(ItemId);
			}
		}));
		WarriorUI::AddPadded(BagList, Row);
	}
}

UHeroInventoryComponent* UWarriorBagWidget::GetInventory() const
{
	const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
	return Hero ? Hero->GetHeroInventoryComponent() : nullptr;
}
