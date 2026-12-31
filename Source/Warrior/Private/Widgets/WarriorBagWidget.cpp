#include "Widgets/WarriorBagWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Controllers/WarriorHeroController.h"
#include "Items/WarriorEquipLoad.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemDisplay.h"
#include "Slate/SObjectWidget.h"
#include "Slate/UMGDragDropOp.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorUIHelpers.h"

namespace
{
	constexpr float EquippedSlotSize = 96.f;
	constexpr float BagCellSize = 64.f;
	/** 놓을 자리의 초록·빨강 표시가 끄는 그림 아래로 비쳐야 한다. */
	constexpr float DraggedOpacity = 0.6f;
	constexpr float DragSourceOpacity = 0.3f;
	const FLinearColor CanDropColor(0.10f, 0.35f, 0.06f, 0.45f);
	const FLinearColor CannotDropColor(0.50f, 0.03f, 0.02f, 0.45f);
}

void UWarriorBagWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	// 판 밖에 놓은 것도 이 화면이 받아야 버릴 수 있다
	SetVisibility(ESlateVisibility::Visible);
	// 가방을 열어도 게임은 멈추지 않으므로 다가오는 적이 보일 만큼만 어둡게 한다
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree, 0.35f);
	PanelArea = Panel->GetParent();
	UHorizontalBox* Columns = Tree.ConstructWidget<UHorizontalBox>();
	Panel->AddChildToVerticalBox(Columns);

	Doll = Tree.ConstructWidget<UHorizontalBox>();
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
	EquipLoadText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14);
	UVerticalBox* EquippedArea = Tree.ConstructWidget<UVerticalBox>();
	EquippedArea->AddChildToVerticalBox(Doll);
	WarriorUI::AddPadded(EquippedArea, EquipLoadText);

	BagGrid = Tree.ConstructWidget<UUniformGridPanel>();
	for (int32 Index = 0; Index < UHeroInventoryComponent::BagColumns * UHeroInventoryComponent::BagRows; ++Index)
	{
		BagGrid->AddChildToUniformGrid(WarriorUI::MakeItemSlot(Tree, nullptr, FVector2D(BagCellSize)),
			Index / UHeroInventoryComponent::BagColumns, Index % UHeroInventoryComponent::BagColumns);
	}
	BagItemLayer = Tree.ConstructWidget<UCanvasPanel>();
	UCanvasPanel* PreviewLayer = Tree.ConstructWidget<UCanvasPanel>();
	PreviewLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	DropPreview = Tree.ConstructWidget<UImage>();
	DropPreview->SetVisibility(ESlateVisibility::Collapsed);
	PreviewLayer->AddChildToCanvas(DropPreview);

	UOverlay* BagLayers = Tree.ConstructWidget<UOverlay>();
	UOverlaySlot* GridSlot = BagLayers->AddChildToOverlay(BagGrid);
	GridSlot->SetHorizontalAlignment(HAlign_Left);
	GridSlot->SetVerticalAlignment(VAlign_Top);
	for (UCanvasPanel* Layer : { BagItemLayer.Get(), PreviewLayer })
	{
		UOverlaySlot* LayerSlot = BagLayers->AddChildToOverlay(Layer);
		LayerSlot->SetHorizontalAlignment(HAlign_Fill);
		LayerSlot->SetVerticalAlignment(VAlign_Fill);
	}

	Details = Tree.ConstructWidget<UVerticalBox>();
	MessageText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, WarriorUI::WarningColor);

	const auto AddColumn = [&Tree, Columns](const FText& Title, UWidget* Content, float Width, float LeftPadding)
	{
		UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>();
		Column->AddChildToVerticalBox(WarriorUI::MakeHeader(Tree, Title));
		USizeBox* ContentBox = Tree.ConstructWidget<USizeBox>();
		ContentBox->SetWidthOverride(Width);
		ContentBox->SetHeightOverride(550.f);
		ContentBox->SetContent(Content);
		Column->AddChildToVerticalBox(ContentBox)->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
		Columns->AddChildToHorizontalBox(Column)->SetPadding(FMargin(LeftPadding, 0.f, 0.f, 0.f));
	};
	AddColumn(INVTEXT("장비"), EquippedArea, EquippedSlotSize * 2.f + 194.f, 0.f);
	AddColumn(INVTEXT("가방"), BagLayers, UHeroInventoryComponent::BagColumns * BagCellSize, 32.f);
	AddColumn(INVTEXT("아이템"), Details, 270.f, 32.f);

	UHorizontalBox* Footer = Tree.ConstructWidget<UHorizontalBox>();
	WarriorUI::AddPadded(Footer, WarriorUI::MakeText(Tree, INVTEXT("Tab 닫기     끌어서 옮기고, 창 밖에 놓으면 버립니다"), 14, WarriorUI::DimTextColor));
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
	if (UWidgetBlueprintLibrary::IsDragDropping())
	{
		UWidgetBlueprintLibrary::CancelDragDrop();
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
	BagItemLayer->ClearChildren();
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
		UWarriorLambdaButton* Button = WarriorUI::MakeItemSlot(Tree, Worn, FVector2D(EquippedSlotSize), INVTEXT("없음"), bSelected, [this, WornId]() { Select(WornId); });
		if (Worn && SlotTag != WarriorGameplayTags::Item_Slot_Weapon)
		{
			MakeDraggable(*Button, *Worn, SlotTag);
		}
		Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	};
	AddEquippedSlot(EquippedColumns[0], WarriorGameplayTags::Item_Slot_Head);
	AddEquippedSlot(EquippedColumns[0], WarriorGameplayTags::Item_Slot_Chest);
	AddEquippedSlot(EquippedColumns[0], WarriorGameplayTags::Item_Slot_Hands);
	AddEquippedSlot(EquippedColumns[0], WarriorGameplayTags::Item_Slot_Legs);
	AddEquippedSlot(EquippedColumns[1], WarriorGameplayTags::Item_Slot_Weapon);
	AddEquippedSlot(EquippedColumns[1], WarriorGameplayTags::Item_Slot_Shield);
	const float CarriedWeight = Hero->GetHeroInventoryComponent()->GetCarriedWeight();
	EquipLoadText->SetText(WarriorItemDisplay::DescribeEquipLoad(CarriedWeight));
	EquipLoadText->SetColorAndOpacity(FSlateColor(WarriorEquipLoad::GetTier(CarriedWeight) == EWarriorEquipLoad::Heavy ? WarriorUI::WarningColor : WarriorUI::TextColor));

	for (const FWarriorBagEntry& Entry : Hero->GetHeroInventoryComponent()->GetBagEntries())
	{
		const FGuid ItemId = Entry.Item.InstanceId;
		const bool bSelected = ItemId == SelectedId;
		if (bSelected)
		{
			SelectedItem = &Entry.Item;
		}
		const FVector2D Size = FVector2D(Entry.Size) * BagCellSize;
		UWarriorLambdaButton* Button = WarriorUI::MakeItemSlot(Tree, &Entry.Item, Size, FText::GetEmpty(), bSelected, [this, ItemId]() { Select(ItemId); });
		MakeDraggable(*Button, Entry.Item);
		UCanvasPanelSlot* ItemSlot = BagItemLayer->AddChildToCanvas(Button);
		ItemSlot->SetPosition(FVector2D(Entry.Cell) * BagCellSize);
		ItemSlot->SetSize(Size);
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
	if (bInBag)
	{
		UWarriorLambdaButton* EquipButton = WarriorUI::MakeButton(Tree, INVTEXT("입기"), [this, ItemId]()
		{
			EquipItem(ItemId);
		});
		if (Definition && Definition->SlotTag == WarriorGameplayTags::Item_Slot_Shield && Equipment->IsHoldingBothHandsWeapon())
		{
			EquipButton->SetIsEnabled(false);
			UTextBlock* Hint = WarriorUI::MakeText(Tree, INVTEXT("양손 무기를 든 동안에는 방패를 끼울 수 없습니다"), 14, WarriorUI::DimTextColor);
			Hint->SetAutoWrapText(true);
			WarriorUI::AddPadded(Details, Hint);
		}
		WarriorUI::AddPadded(Buttons, EquipButton);
		WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("버리기"), [this, ItemId]()
		{
			DropItem(ItemId);
		}));
	}
	else if (SelectedWornSlot != WarriorGameplayTags::Item_Slot_Weapon)
	{
		WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("벗기"), [this, SelectedWornSlot]()
		{
			UnequipItem(SelectedWornSlot);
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

void UWarriorBagWidget::EquipItem(const FGuid& ItemId)
{
	UHeroInventoryComponent* Inventory = GetInventory();
	if (!Inventory)
	{
		return;
	}
	// 고른 채로 두면 더블클릭의 두 번째 클릭이 같은 자리에 새로 생긴 버튼을 누른다
	const FGuid PreviousId = SelectedId;
	SelectedId.Invalidate();
	const EWarriorBagResult Result = Inventory->EquipFromBag(ItemId);
	if (Result != EWarriorBagResult::Done)
	{
		SelectedId = PreviousId;
		MessageText->SetText(Result == EWarriorBagResult::NoRoom ? INVTEXT("입던 것을 넣을 자리가 없습니다. 양손 무기는 방패 자리도 필요합니다") : INVTEXT("지금은 입을 수 없습니다"));
	}
}

void UWarriorBagWidget::UnequipItem(const FGameplayTag& SlotTag, TOptional<FIntPoint> Cell)
{
	UHeroInventoryComponent* Inventory = GetInventory();
	if (!Inventory)
	{
		return;
	}
	const FGuid PreviousId = SelectedId;
	SelectedId.Invalidate();
	const EWarriorBagResult Result = Inventory->UnequipToBag(SlotTag, Cell);
	if (Result != EWarriorBagResult::Done)
	{
		SelectedId = PreviousId;
		MessageText->SetText(Result == EWarriorBagResult::NoRoom ? INVTEXT("가방에 자리가 없습니다") : INVTEXT("지금은 벗을 수 없습니다"));
	}
}

void UWarriorBagWidget::DropItem(const FGuid& ItemId)
{
	SelectedId.Invalidate();
	if (UHeroInventoryComponent* Inventory = GetInventory())
	{
		Inventory->DropFromBag(ItemId);
	}
}

void UWarriorBagWidget::MakeDraggable(UWarriorLambdaButton& Button, const FWarriorItemInstance& Item, const FGameplayTag& WornSlot)
{
	Button.SetAllowDragDrop(true);
	Button.OnButtonDragDetected.BindWeakLambda(this, [this, Item, WornSlot, SourceButton = TWeakObjectPtr<UWidget>(&Button)](const FGeometry& Geometry, const FPointerEvent& Event)
	{
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
		UWarriorItemDragOperation* Drag = NewObject<UWarriorItemDragOperation>(this);
		Drag->ItemId = Item.InstanceId;
		Drag->BagSize = Definition ? Definition->BagSize : FIntPoint(1, 1);
		Drag->WornSlot = WornSlot;
		Drag->Pivot = EDragPivot::CenterCenter;
		Drag->DefaultDragVisual = WarriorUI::MakeItemSlot(*WidgetTree, &Item, FVector2D(Drag->BagSize) * BagCellSize);
		Drag->DefaultDragVisual->SetRenderOpacity(DraggedOpacity);
		Drag->SourceButton = SourceButton;
		if (UWidget* Source = SourceButton.Get())
		{
			Source->SetRenderOpacity(DragSourceOpacity);
		}
		return FReply::Handled().BeginDragDrop(FUMGDragDropOp::New(Drag, Event.GetPointerIndex(), Event.GetScreenSpacePosition(), Geometry.GetAbsolutePosition(),
			UWidgetLayoutLibrary::GetViewportScale(this), StaticCastSharedPtr<SObjectWidget>(GetCachedWidget())));
	});
}

bool UWarriorBagWidget::NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UWarriorItemDragOperation* Drag = Cast<UWarriorItemDragOperation>(InOperation);
	const UHeroInventoryComponent* Inventory = GetInventory();
	if (!Drag || !Inventory)
	{
		return false;
	}

	ClearDropHint();
	const FVector2D Position = InDragDropEvent.GetScreenSpacePosition();
	if (const TOptional<FIntPoint> Cell = FindDropCell(Position, Drag->BagSize))
	{
		UCanvasPanelSlot* PreviewSlot = CastChecked<UCanvasPanelSlot>(DropPreview->Slot);
		PreviewSlot->SetPosition(FVector2D(*Cell) * BagCellSize);
		PreviewSlot->SetSize(FVector2D(Drag->BagSize) * BagCellSize);
		DropPreview->SetColorAndOpacity(Inventory->CanPlaceInBag(*Cell, Drag->BagSize, Drag->ItemId) ? CanDropColor : CannotDropColor);
		DropPreview->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else if (!Drag->WornSlot.IsValid() && !PanelArea->GetCachedGeometry().IsUnderLocation(Position))
	{
		MessageText->SetText(INVTEXT("놓으면 바닥에 버립니다"));
	}
	return true;
}

bool UWarriorBagWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UWarriorItemDragOperation* Drag = Cast<UWarriorItemDragOperation>(InOperation);
	UHeroInventoryComponent* Inventory = GetInventory();
	if (!Drag || !Inventory)
	{
		return false;
	}

	EndDrag(InOperation);
	const FVector2D Position = InDragDropEvent.GetScreenSpacePosition();
	if (const TOptional<FIntPoint> Cell = FindDropCell(Position, Drag->BagSize))
	{
		if (!Inventory->CanPlaceInBag(*Cell, Drag->BagSize, Drag->ItemId))
		{
			MessageText->SetText(INVTEXT("그 자리에는 놓을 수 없습니다"));
		}
		else if (Drag->WornSlot.IsValid())
		{
			UnequipItem(Drag->WornSlot, Cell);
		}
		else
		{
			Inventory->MoveInBag(Drag->ItemId, *Cell);
		}
	}
	else if (!Drag->WornSlot.IsValid())
	{
		if (Doll->GetCachedGeometry().IsUnderLocation(Position))
		{
			EquipItem(Drag->ItemId);
		}
		else if (!PanelArea->GetCachedGeometry().IsUnderLocation(Position))
		{
			DropItem(Drag->ItemId);
		}
	}
	return true;
}

void UWarriorBagWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);
	EndDrag(InOperation);
}

TOptional<FIntPoint> UWarriorBagWidget::FindDropCell(const FVector2D& ScreenPosition, const FIntPoint& Size) const
{
	const FGeometry& Geometry = BagGrid->GetCachedGeometry();
	if (!Geometry.IsUnderLocation(ScreenPosition))
	{
		return {};
	}
	const FVector2D TopLeft = FVector2D(Geometry.AbsoluteToLocal(ScreenPosition)) / BagCellSize - FVector2D(Size) * 0.5f;
	return FIntPoint(FMath::Clamp(FMath::RoundToInt32(TopLeft.X), 0, UHeroInventoryComponent::BagColumns - Size.X),
		FMath::Clamp(FMath::RoundToInt32(TopLeft.Y), 0, UHeroInventoryComponent::BagRows - Size.Y));
}

void UWarriorBagWidget::ClearDropHint()
{
	DropPreview->SetVisibility(ESlateVisibility::Collapsed);
	MessageText->SetText(FText::GetEmpty());
}

void UWarriorBagWidget::EndDrag(UDragDropOperation* Operation)
{
	ClearDropHint();
	const UWarriorItemDragOperation* Drag = Cast<UWarriorItemDragOperation>(Operation);
	if (UWidget* Source = Drag ? Drag->SourceButton.Get() : nullptr)
	{
		Source->SetRenderOpacity(1.f);
	}
}

UHeroInventoryComponent* UWarriorBagWidget::GetInventory() const
{
	const AWarriorHeroCharacter* Hero = GetOwningPlayerPawn<AWarriorHeroCharacter>();
	return Hero ? Hero->GetHeroInventoryComponent() : nullptr;
}
