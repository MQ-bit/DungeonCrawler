#include "Widgets/WarriorBagWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Controllers/WarriorHeroController.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemDisplay.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorUIHelpers.h"

namespace
{
	constexpr float EquippedSlotSize = 96.f;
	constexpr float BagSlotSize = 80.f;
	constexpr int32 BagColumns = 5;
	/** 비어 있어도 보여 주는 칸 수. 넘치면 줄이 늘고 스크롤된다. */
	constexpr int32 MinBagCells = 25;
}

void UWarriorBagWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	// 가방을 열어도 게임은 멈추지 않으므로 다가오는 적이 보일 만큼만 어둡게 한다
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree, 0.35f);
	UHorizontalBox* Columns = Tree.ConstructWidget<UHorizontalBox>();
	Panel->AddChildToVerticalBox(Columns);

	UHorizontalBox* Doll = Tree.ConstructWidget<UHorizontalBox>();
	for (TObjectPtr<UVerticalBox>& Column : EquippedColumns)
	{
		Column = Tree.ConstructWidget<UVerticalBox>();
	}
	UImage* Silhouette = Tree.ConstructWidget<UImage>();
	Silhouette->SetBrush(WarriorUI::MakeSkinBrush(TEXT("Silhouette"), FVector2D(170.f, 340.f), FMargin(0.f), FLinearColor::Transparent));
	USizeBox* SilhouetteBox = Tree.ConstructWidget<USizeBox>();
	SilhouetteBox->SetWidthOverride(170.f);
	SilhouetteBox->SetHeightOverride(340.f);
	SilhouetteBox->SetContent(Silhouette);
	WarriorUI::AddPadded(Doll, EquippedColumns[0]);
	WarriorUI::AddPadded(Doll, SilhouetteBox);
	WarriorUI::AddPadded(Doll, EquippedColumns[1]);

	BagGrid = Tree.ConstructWidget<UUniformGridPanel>();
	BagGrid->SetSlotPadding(FMargin(2.f));
	// 가방은 개수 제한이 없어서, 높이를 묶지 않으면 아래 줄이 화면 밖으로 잘린다
	UScrollBox* BagScroll = WarriorUI::MakeScrollBox(Tree, BagGrid);

	Details = Tree.ConstructWidget<UVerticalBox>();
	MessageText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, WarriorUI::WarningColor);

	const auto AddColumn = [&Tree, Columns](const FText& Title, UWidget* Content, float Width, float LeftPadding)
	{
		UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>();
		Column->AddChildToVerticalBox(WarriorUI::MakeHeader(Tree, Title));
		USizeBox* ContentBox = Tree.ConstructWidget<USizeBox>();
		ContentBox->SetWidthOverride(Width);
		ContentBox->SetHeightOverride(424.f);
		ContentBox->SetContent(Content);
		Column->AddChildToVerticalBox(ContentBox)->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
		Columns->AddChildToHorizontalBox(Column)->SetPadding(FMargin(LeftPadding, 0.f, 0.f, 0.f));
	};
	AddColumn(INVTEXT("장비"), Doll, EquippedSlotSize * 2.f + 194.f, 0.f);
	AddColumn(INVTEXT("가방"), BagScroll, BagColumns * (BagSlotSize + 4.f) + 16.f, 32.f);
	AddColumn(INVTEXT("아이템"), Details, 270.f, 32.f);

	UHorizontalBox* Footer = Tree.ConstructWidget<UHorizontalBox>();
	WarriorUI::AddPadded(Footer, WarriorUI::MakeText(Tree, INVTEXT("Tab 닫기"), 14, WarriorUI::DimTextColor));
	WarriorUI::AddPadded(Footer, MessageText);
	Panel->AddChildToVerticalBox(Footer)->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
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
	for (UVerticalBox* Column : EquippedColumns)
	{
		Column->ClearChildren();
	}
	BagGrid->ClearChildren();
	Details->ClearChildren();

	const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
	if (!Hero)
	{
		return;
	}
	UWidgetTree& Tree = *WidgetTree;
	const UHeroEquipmentComponent* Equipment = Hero->GetHeroEquipmentComponent();
	const FWarriorItemInstance* SelectedItem = nullptr;
	FGameplayTag SelectedWornSlot;

	const auto AddEquippedSlot = [&](UVerticalBox* Column, const FGameplayTag& SlotTag)
	{
		const FWarriorItemInstance* Worn = Equipment->FindEquippedItem(SlotTag);
		const bool bSelected = Worn && Worn->InstanceId == SelectedId;
		if (bSelected)
		{
			SelectedItem = Worn;
			SelectedWornSlot = SlotTag;
		}
		const FGuid WornId = Worn ? Worn->InstanceId : FGuid();
		Column->AddChildToVerticalBox(WarriorUI::MakeText(Tree, WarriorItemDisplay::GetSlotName(SlotTag), 14, WarriorUI::DimTextColor));
		Column->AddChildToVerticalBox(WarriorUI::MakeItemSlot(Tree, Worn, EquippedSlotSize, INVTEXT("없음"), bSelected, [this, WornId]() { Select(WornId); }))
			->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	};
	AddEquippedSlot(EquippedColumns[0], WarriorGameplayTags::Item_Slot_Head);
	AddEquippedSlot(EquippedColumns[0], WarriorGameplayTags::Item_Slot_Chest);
	AddEquippedSlot(EquippedColumns[0], WarriorGameplayTags::Item_Slot_Legs);
	AddEquippedSlot(EquippedColumns[1], WarriorGameplayTags::Item_Slot_Weapon);
	AddEquippedSlot(EquippedColumns[1], WarriorGameplayTags::Item_Slot_Shield);

	const TArray<FWarriorItemInstance>& BagItems = Hero->GetHeroInventoryComponent()->GetBagItems();
	const int32 CellCount = FMath::Max(MinBagCells, FMath::DivideAndRoundUp(BagItems.Num(), BagColumns) * BagColumns);
	for (int32 Index = 0; Index < CellCount; ++Index)
	{
		UWidget* Cell;
		if (BagItems.IsValidIndex(Index))
		{
			const FWarriorItemInstance& Item = BagItems[Index];
			const FGuid ItemId = Item.InstanceId;
			const bool bSelected = ItemId == SelectedId;
			if (bSelected)
			{
				SelectedItem = &Item;
			}
			Cell = WarriorUI::MakeItemSlot(Tree, &Item, BagSlotSize, FText::GetEmpty(), bSelected, [this, ItemId]() { Select(ItemId); });
		}
		else
		{
			Cell = WarriorUI::MakeItemSlot(Tree, nullptr, BagSlotSize);
		}
		BagGrid->AddChildToUniformGrid(Cell, Index / BagColumns, Index % BagColumns);
	}

	if (!SelectedItem)
	{
		UTextBlock* Hint = WarriorUI::MakeText(Tree, INVTEXT("칸을 누르면 설명이 나옵니다"), 14, WarriorUI::DimTextColor);
		Hint->SetAutoWrapText(true);
		WarriorUI::AddPadded(Details, Hint);
		return;
	}

	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(SelectedItem->DefinitionId);
	const bool bInBag = !SelectedWornSlot.IsValid();
	WarriorUI::AddItemDetails(Tree, *Details, *SelectedItem, bInBag, bInBag && Definition ? Equipment->FindEquippedItem(Definition->SlotTag) : nullptr);

	UHorizontalBox* Buttons = Tree.ConstructWidget<UHorizontalBox>();
	const FGuid ItemId = SelectedId;
	// 고른 채로 두면 더블클릭의 두 번째 클릭이 같은 자리에 새로 생긴 버튼을 누른다
	if (bInBag)
	{
		WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("입기"), [this, ItemId]()
		{
			SelectedId.Invalidate();
			UHeroInventoryComponent* Inventory = GetInventory();
			if (Inventory && !Inventory->EquipFromBag(ItemId))
			{
				SelectedId = ItemId;
				MessageText->SetText(INVTEXT("지금은 입을 수 없습니다"));
			}
		}));
		WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("버리기"), [this, ItemId]()
		{
			SelectedId.Invalidate();
			if (UHeroInventoryComponent* Inventory = GetInventory())
			{
				Inventory->DropFromBag(ItemId);
			}
		}));
	}
	else if (SelectedWornSlot != WarriorGameplayTags::Item_Slot_Weapon && SelectedWornSlot != WarriorGameplayTags::Item_Slot_Shield)
	{
		WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("벗기"), [this, SelectedWornSlot]()
		{
			SelectedId.Invalidate();
			if (UHeroInventoryComponent* Inventory = GetInventory())
			{
				Inventory->UnequipToBag(SelectedWornSlot);
			}
		}));
	}
	else
	{
		UTextBlock* Hint = WarriorUI::MakeText(Tree, INVTEXT("비워 둘 수 없습니다. 가방의 다른 것을 입으면 바뀝니다."), 14, WarriorUI::DimTextColor);
		Hint->SetAutoWrapText(true);
		WarriorUI::AddPadded(Details, Hint);
	}
	Details->AddChildToVerticalBox(Buttons)->SetPadding(FMargin(-4.f, 12.f, 0.f, 0.f));
}

void UWarriorBagWidget::Select(const FGuid& ItemId)
{
	SelectedId = ItemId;
	Rebuild();
}

UHeroInventoryComponent* UWarriorBagWidget::GetInventory() const
{
	const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
	return Hero ? Hero->GetHeroInventoryComponent() : nullptr;
}
