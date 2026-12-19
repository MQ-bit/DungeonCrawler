#include "Widgets/WarriorUIHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Input/Events.h"
#include "Widgets/WarriorLambdaButton.h"

namespace WarriorUI
{
	UTextBlock* MakeText(UWidgetTree& Tree, const FText& Text, int32 FontSize, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree.ConstructWidget<UTextBlock>();
		Block->SetText(Text);
		Block->SetColorAndOpacity(FSlateColor(Color));
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = FontSize;
		Block->SetFont(Font);
		return Block;
	}

	UWarriorLambdaButton* MakeButton(UWidgetTree& Tree, const FText& Label, TFunction<void()> OnClicked)
	{
		UWarriorLambdaButton* Button = Tree.ConstructWidget<UWarriorLambdaButton>();
		Button->OnClickedNative = MoveTemp(OnClicked);
		Button->AddChild(MakeText(Tree, Label, 14, FLinearColor::Black));
		return Button;
	}

	UVerticalBox* MakeCenteredPanel(UWidgetTree& Tree)
	{
		UOverlay* Root = Tree.ConstructWidget<UOverlay>();
		Tree.RootWidget = Root;

		UBorder* Panel = Tree.ConstructWidget<UBorder>();
		Panel->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.85f));
		Panel->SetPadding(FMargin(24.f));
		UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel);
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Center);

		UVerticalBox* Content = Tree.ConstructWidget<UVerticalBox>();
		Panel->SetContent(Content);
		return Content;
	}

	void AddPadded(UPanelWidget* Parent, UWidget* Child)
	{
		UPanelSlot* ChildSlot = Parent->AddChild(Child);
		if (UVerticalBoxSlot* VerticalSlot = Cast<UVerticalBoxSlot>(ChildSlot))
		{
			VerticalSlot->SetPadding(FMargin(0.f, 4.f));
		}
		else if (UHorizontalBoxSlot* HorizontalSlot = Cast<UHorizontalBoxSlot>(ChildSlot))
		{
			HorizontalSlot->SetPadding(FMargin(4.f, 0.f));
			HorizontalSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	bool IsCloseKey(const FKeyEvent& KeyEvent)
	{
		// 꾹 누른 Tab의 반복 입력이 닫힌 뒤 게임 입력으로 넘어가 가방을 다시 연다
		return !KeyEvent.IsRepeat() && (KeyEvent.GetKey() == EKeys::Tab || KeyEvent.GetKey() == EKeys::Escape);
	}
}
