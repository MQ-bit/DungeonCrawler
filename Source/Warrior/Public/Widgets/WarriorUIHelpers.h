#pragma once

#include "CoreMinimal.h"

class UPanelWidget;
class UTextBlock;
class UVerticalBox;
class UWarriorLambdaButton;
class UWidget;
class UWidgetTree;
struct FKeyEvent;

/** C++로 위젯 트리를 짤 때 쓰는 도우미 */
namespace WarriorUI
{
	UTextBlock* MakeText(UWidgetTree& Tree, const FText& Text, int32 FontSize = 16, const FLinearColor& Color = FLinearColor::White);

	UWarriorLambdaButton* MakeButton(UWidgetTree& Tree, const FText& Label, TFunction<void()> OnClicked);

	/** 루트를 화면 전체 오버레이로 두고, 가운데 어두운 판 안의 세로 상자를 돌려준다. */
	UVerticalBox* MakeCenteredPanel(UWidgetTree& Tree);

	/** 세로 상자에는 위아래, 가로 상자에는 좌우 여백을 두고 붙인다. */
	void AddPadded(UPanelWidget* Parent, UWidget* Child);

	/** 카드와 가방을 닫는 키: Tab, Escape */
	bool IsCloseKey(const FKeyEvent& KeyEvent);
}
