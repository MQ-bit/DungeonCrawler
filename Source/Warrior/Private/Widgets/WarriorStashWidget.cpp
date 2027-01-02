#include "Widgets/WarriorStashWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameModes/WarriorDungeonGameMode.h"
#include "Items/WarriorItemDisplay.h"
#include "Items/WarriorStash.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorStashSelection.h"
#include "Widgets/WarriorUIHelpers.h"

namespace
{
	FText GetDifficultyName(EWarriorGameDifficulty Difficulty)
	{
		switch (Difficulty)
		{
		case EWarriorGameDifficulty::Normal:    return INVTEXT("보통");
		case EWarriorGameDifficulty::Hard:      return INVTEXT("어려움");
		case EWarriorGameDifficulty::Challenge: return INVTEXT("도전");
		default:                                return INVTEXT("쉬움");
		}
	}
}

void UWarriorStashWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree, 0.6f);
	UHorizontalBox* Columns = Tree.ConstructWidget<UHorizontalBox>();
	Panel->AddChildToVerticalBox(Columns);
	UVerticalBox* Loadout = Tree.ConstructWidget<UVerticalBox>();
	UVerticalBox* Supplies = Tree.ConstructWidget<UVerticalBox>();
	Columns->AddChildToHorizontalBox(Loadout);
	USizeBox* SuppliesBox = Tree.ConstructWidget<USizeBox>();
	SuppliesBox->SetWidthOverride(290.f);
	SuppliesBox->SetContent(Supplies);
	Columns->AddChildToHorizontalBox(SuppliesBox)->SetPadding(FMargin(36.f, 0.f, 0.f, 0.f));

	Loadout->AddChildToVerticalBox(WarriorUI::MakeHeader(Tree, INVTEXT("가져갈 장비")));
	for (const FGameplayTag& SlotTag : { WarriorGameplayTags::Item_Slot_Head.GetTag(), WarriorGameplayTags::Item_Slot_Chest.GetTag(),
		WarriorGameplayTags::Item_Slot_Hands.GetTag(), WarriorGameplayTags::Item_Slot_Legs.GetTag(), WarriorGameplayTags::Item_Slot_Shield.GetTag(), WarriorGameplayTags::Item_Slot_Weapon.GetTag() })
	{
		const int32 RowIndex = Rows.Num();
		FSlotRow& Row = Rows.AddDefaulted_GetRef();
		Row.SlotTag = SlotTag;
		Row.IconBox = Tree.ConstructWidget<USizeBox>();
		Row.ItemText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 18);
		Row.StatsText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, WarriorUI::DimTextColor);
		Row.StatsText->SetAutoWrapText(true);
		Row.SellButton = WarriorUI::MakeButton(Tree, INVTEXT("팔기"), [this, RowIndex]() { SellSelected(RowIndex); });

		UVerticalBox* Texts = Tree.ConstructWidget<UVerticalBox>();
		Texts->AddChildToVerticalBox(Row.ItemText);
		Texts->AddChildToVerticalBox(Row.StatsText);
		// 아이템을 넘길 때마다 화살표와 팔기 버튼이 움직이지 않게 폭을 묶는다
		USizeBox* TextsBox = Tree.ConstructWidget<USizeBox>();
		TextsBox->SetWidthOverride(330.f);
		TextsBox->SetContent(Texts);
		USizeBox* SellBox = Tree.ConstructWidget<USizeBox>();
		SellBox->SetWidthOverride(168.f);
		SellBox->SetContent(Row.SellButton);

		UHorizontalBox* Line = Tree.ConstructWidget<UHorizontalBox>();
		WarriorUI::AddPadded(Line, WarriorUI::MakeButton(Tree, INVTEXT("<"), [this, RowIndex]() { Cycle(RowIndex, -1); }));
		WarriorUI::AddPadded(Line, Row.IconBox);
		WarriorUI::AddPadded(Line, WarriorUI::MakeButton(Tree, INVTEXT(">"), [this, RowIndex]() { Cycle(RowIndex, 1); }));
		UHorizontalBoxSlot* TextsSlot = Line->AddChildToHorizontalBox(TextsBox);
		TextsSlot->SetPadding(FMargin(12.f, 0.f));
		TextsSlot->SetVerticalAlignment(VAlign_Center);
		WarriorUI::AddPadded(Line, SellBox);
		WarriorUI::AddPadded(Loadout, Line);
	}

	Supplies->AddChildToVerticalBox(WarriorUI::MakeHeader(Tree, INVTEXT("창고")));
	GoldText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 20, FLinearColor(0.80f, 0.55f, 0.16f));
	WarriorUI::AddPadded(Supplies, GoldText);
	for (const EWarriorPotionType Type : { EWarriorPotionType::Health, EWarriorPotionType::Mana })
	{
		const int32 Index = static_cast<int32>(Type);
		PotionTexts[Index] = WarriorUI::MakeText(Tree, FText::GetEmpty());
		PotionBuyButtons[Index] = WarriorUI::MakeButton(Tree, FText::Format(INVTEXT("사기 ({0}골드)"), UWarriorStash::GetPotionPrice(Type)),
			[this, Type]() { BuyPotion(Type); });
		Supplies->AddChildToVerticalBox(PotionTexts[Index])->SetPadding(FMargin(0.f, 16.f, 0.f, 4.f));
		Supplies->AddChildToVerticalBox(PotionBuyButtons[Index])->SetHorizontalAlignment(HAlign_Left);
	}

	StartButton = WarriorUI::MakeButton(Tree, INVTEXT("출정"), [this]() { StartRun(); }, true);
	StartButton->SetIsEnabled(false);
	Supplies->AddChildToVerticalBox(StartButton)->SetPadding(FMargin(0.f, 48.f, 0.f, 8.f));
	if (const AWarriorDungeonGameMode* GameMode = GetWorld()->GetAuthGameMode<AWarriorDungeonGameMode>())
	{
		UTextBlock* DifficultyText = WarriorUI::MakeText(Tree, FText::Format(INVTEXT("난이도 {0}\n높을수록 희귀와 영웅 장비가 더 잘 나옵니다"),
			GetDifficultyName(GameMode->GetCurrentGameDifficulty())), 14, WarriorUI::DimTextColor);
		DifficultyText->SetAutoWrapText(true);
		WarriorUI::AddPadded(Supplies, DifficultyText);
	}
	MessageText = WarriorUI::MakeText(Tree, FText::GetEmpty(), 14, WarriorUI::WarningColor);
	WarriorUI::AddPadded(Supplies, MessageText);

	RefreshOptions();
}

void UWarriorStashWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AWarriorDungeonGameMode* GameMode = GetWorld()->GetAuthGameMode<AWarriorDungeonGameMode>();
	StartButton->SetIsEnabled(GameMode && GameMode->IsDungeonReady());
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
	Row.IconBox->SetContent(WarriorUI::MakeItemSlot(*WidgetTree, Choice.GetPtrOrNull(), FVector2D(76.f), WarriorItemDisplay::GetSlotName(Row.SlotTag)));
	Row.bAskingToSell = false;
	UTextBlock* SellLabel = Cast<UTextBlock>(Row.SellButton->GetContent());
	if (!Choice.IsSet())
	{
		Row.ItemText->SetText(Row.SlotTag == WarriorGameplayTags::Item_Slot_Weapon ? INVTEXT("기본 도끼")
			: Row.SlotTag == WarriorGameplayTags::Item_Slot_Shield ? INVTEXT("기본 방패") : INVTEXT("없음"));
		Row.ItemText->SetColorAndOpacity(FSlateColor(WarriorUI::DimTextColor));
		Row.StatsText->SetVisibility(ESlateVisibility::Collapsed);
		Row.SellButton->SetIsEnabled(false);
		SellLabel->SetText(INVTEXT("팔기"));
		return;
	}

	const FWarriorItemInstance& Item = Choice.GetValue();
	Row.ItemText->SetText(FText::Format(INVTEXT("{0} ({1})  {2}/{3}"), WarriorItemDisplay::GetItemName(Item), WarriorItemDisplay::GetRarityName(Item.Rarity),
		Row.Index, Row.Options.Num() - 1));
	Row.ItemText->SetColorAndOpacity(FSlateColor(WarriorItemDisplay::GetRarityColor(Item.Rarity)));
	Row.StatsText->SetVisibility(ESlateVisibility::HitTestInvisible);
	Row.StatsText->SetText(FText::FromString(WarriorItemDisplay::DescribeStats(Item).ToString().Replace(TEXT("\n"), TEXT(" · "))));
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
	if (Choice.IsSet() && !Rows[RowIndex].bAskingToSell)
	{
		Rows[RowIndex].bAskingToSell = true;
		Cast<UTextBlock>(Rows[RowIndex].SellButton->GetContent())->SetText(FText::Format(INVTEXT("정말? ({0}골드)"), UWarriorStash::GetSellPrice(Choice->Rarity)));
		return;
	}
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
