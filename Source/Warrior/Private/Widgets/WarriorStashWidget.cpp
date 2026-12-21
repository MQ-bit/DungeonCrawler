#include "Widgets/WarriorStashWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "GameModes/WarriorDungeonGameMode.h"
#include "Items/WarriorItemDisplay.h"
#include "Items/WarriorStash.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorStashSelection.h"
#include "Widgets/WarriorUIHelpers.h"

void UWarriorStashWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree);
	WarriorUI::AddPadded(Panel, WarriorUI::MakeText(Tree, INVTEXT("창고"), 26));
	GoldText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 18, FLinearColor(1.f, 0.85f, 0.3f));
	WarriorUI::AddPadded(Panel, GoldText);

	for (const EWarriorPotionType Type : { EWarriorPotionType::Health, EWarriorPotionType::Mana })
	{
		const int32 Index = static_cast<int32>(Type);
		PotionTexts[Index] = WarriorUI::MakeText(Tree, FText::GetEmpty());
		PotionBuyButtons[Index] = WarriorUI::MakeButton(Tree, FText::Format(INVTEXT("사기 ({0}골드)"), UWarriorStash::GetPotionPrice(Type)),
			[this, Type]() { BuyPotion(Type); });
		UHorizontalBox* Line = Tree.ConstructWidget<UHorizontalBox>();
		WarriorUI::AddPadded(Line, PotionTexts[Index]);
		WarriorUI::AddPadded(Line, PotionBuyButtons[Index]);
		WarriorUI::AddPadded(Panel, Line);
	}

	for (const FGameplayTag& SlotTag : { WarriorGameplayTags::Item_Slot_Head.GetTag(), WarriorGameplayTags::Item_Slot_Chest.GetTag(),
		WarriorGameplayTags::Item_Slot_Legs.GetTag(), WarriorGameplayTags::Item_Slot_Shield.GetTag(), WarriorGameplayTags::Item_Slot_Weapon.GetTag() })
	{
		const int32 RowIndex = Rows.Num();
		FSlotRow& Row = Rows.AddDefaulted_GetRef();
		Row.SlotTag = SlotTag;
		Row.ItemText = WarriorUI::MakeText(Tree, FText::GetEmpty());
		Row.SellButton = WarriorUI::MakeButton(Tree, INVTEXT("팔기"), [this, RowIndex]() { SellSelected(RowIndex); });

		UHorizontalBox* Line = Tree.ConstructWidget<UHorizontalBox>();
		WarriorUI::AddPadded(Line, WarriorUI::MakeText(Tree, WarriorItemDisplay::GetSlotName(SlotTag), 18));
		WarriorUI::AddPadded(Line, WarriorUI::MakeButton(Tree, INVTEXT("<"), [this, RowIndex]() { Cycle(RowIndex, -1); }));
		WarriorUI::AddPadded(Line, Row.ItemText);
		WarriorUI::AddPadded(Line, WarriorUI::MakeButton(Tree, INVTEXT(">"), [this, RowIndex]() { Cycle(RowIndex, 1); }));
		WarriorUI::AddPadded(Line, Row.SellButton);
		WarriorUI::AddPadded(Panel, Line);
	}

	MessageText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, FLinearColor(1.f, 0.35f, 0.35f));
	WarriorUI::AddPadded(Panel, MessageText);
	WarriorUI::AddPadded(Panel, WarriorUI::MakeButton(Tree, INVTEXT("출정"), [this]() { StartRun(); }));

	RefreshOptions();
}

void UWarriorStashWidget::RefreshOptions()
{
	const UWarriorStash* Stash = GetStash();
	if (!Stash)
	{
		return;
	}
	for (FSlotRow& Row : Rows)
	{
		Row.Options = WarriorStashSelection::BuildSlotOptions(Stash->GetItems(), Row.SlotTag);
		Row.Index = FMath::Clamp(Row.Index, 0, Row.Options.Num() - 1);
		RefreshRow(Row);
	}
	GoldText->SetText(FText::Format(INVTEXT("골드 {0}"), Stash->GetGold()));
	RefreshPotions();
}

void UWarriorStashWidget::RefreshRow(FSlotRow& Row) const
{
	const TOptional<FWarriorItemInstance>& Choice = Row.Options[Row.Index];
	UTextBlock* SellLabel = Cast<UTextBlock>(Row.SellButton->GetContent());
	if (!Choice.IsSet())
	{
		Row.ItemText->SetText(Row.SlotTag == WarriorGameplayTags::Item_Slot_Weapon ? INVTEXT("기본 도끼") : INVTEXT("없음"));
		Row.ItemText->SetColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)));
		Row.SellButton->SetIsEnabled(false);
		SellLabel->SetText(INVTEXT("팔기"));
		return;
	}

	const FWarriorItemInstance& Item = Choice.GetValue();
	Row.ItemText->SetText(FText::Format(INVTEXT("{0} ({1})  {2}/{3}\n{4}"), WarriorItemDisplay::GetItemName(Item), WarriorItemDisplay::GetRarityName(Item.Rarity),
		Row.Index, Row.Options.Num() - 1, WarriorItemDisplay::DescribeStats(Item)));
	Row.ItemText->SetColorAndOpacity(FSlateColor(WarriorItemDisplay::GetRarityColor(Item.Rarity)));
	Row.SellButton->SetIsEnabled(true);
	SellLabel->SetText(FText::Format(INVTEXT("팔기 ({0}골드)"), UWarriorStash::GetSellPrice(Item.Rarity)));
}

void UWarriorStashWidget::Cycle(int32 RowIndex, int32 Step)
{
	FSlotRow& Row = Rows[RowIndex];
	const int32 Count = Row.Options.Num();
	Row.Index = (Row.Index + Step + Count) % Count;
	RefreshRow(Row);
}

void UWarriorStashWidget::SellSelected(int32 RowIndex)
{
	const TOptional<FWarriorItemInstance>& Choice = Rows[RowIndex].Options[Rows[RowIndex].Index];
	UWarriorStash* Stash = GetStash();
	if (Choice.IsSet() && Stash && Stash->SellItem(Choice->InstanceId))
	{
		// 다음 아이템이 골라진 채로 남으면 더블클릭의 두 번째 클릭이 그것까지 판다
		Rows[RowIndex].Index = 0;
		RefreshOptions();
	}
}

void UWarriorStashWidget::BuyPotion(EWarriorPotionType Type)
{
	if (UWarriorStash* Stash = GetStash(); Stash && Stash->BuyPotion(Type))
	{
		GoldText->SetText(FText::Format(INVTEXT("골드 {0}"), Stash->GetGold()));
		RefreshPotions();
	}
}

void UWarriorStashWidget::RefreshPotions() const
{
	const UWarriorStash* Stash = GetStash();
	if (!Stash)
	{
		return;
	}
	for (const EWarriorPotionType Type : { EWarriorPotionType::Health, EWarriorPotionType::Mana })
	{
		const int32 Index = static_cast<int32>(Type);
		PotionTexts[Index]->SetText(FText::Format(Type == EWarriorPotionType::Health ? INVTEXT("체력 포션 {0}개") : INVTEXT("마나 포션 {0}개"),
			Stash->GetPotionCount(Type)));
		PotionBuyButtons[Index]->SetIsEnabled(Stash->GetGold() >= UWarriorStash::GetPotionPrice(Type));
	}
}

void UWarriorStashWidget::StartRun()
{
	TArray<FGuid> LoadoutIds;
	for (const FSlotRow& Row : Rows)
	{
		if (const TOptional<FWarriorItemInstance>& Choice = Row.Options[Row.Index]; Choice.IsSet())
		{
			LoadoutIds.Add(Choice->InstanceId);
		}
	}

	AWarriorDungeonGameMode* GameMode = GetWorld()->GetAuthGameMode<AWarriorDungeonGameMode>();
	if (!GameMode || !GameMode->StartRun(LoadoutIds))
	{
		MessageText->SetText(INVTEXT("지금은 출정할 수 없습니다"));
	}
}

UWarriorStash* UWarriorStashWidget::GetStash() const
{
	UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>();
	return GameInstance ? GameInstance->GetStash() : nullptr;
}
