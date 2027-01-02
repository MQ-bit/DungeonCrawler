#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"

class UPanelWidget;
class UProgressBar;
class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UWarriorLambdaButton;
class UWidget;
class UWidgetTree;
struct FKeyEvent;
struct FWarriorItemInstance;

/** C++로 위젯 트리를 짤 때 쓰는 도우미와 공통 스타일 */
namespace WarriorUI
{
	/** 낡은 양피지색 글자. 검은 판 위에서 대비 4.5:1을 넘긴다. */
	inline const FLinearColor TextColor(0.68f, 0.58f, 0.42f);
	inline const FLinearColor DimTextColor(0.32f, 0.27f, 0.20f);
	inline const FLinearColor WarningColor(0.76f, 0.11f, 0.07f);
	inline const FLinearColor BetterColor(0.20f, 0.46f, 0.14f);

	inline const FLinearColor StaminaColor(0.42f, 0.34f, 0.14f);
	inline const FLinearColor ManaColor(0.07f, 0.14f, 0.30f);
	inline const FLinearColor ExtractionColor(0.50f, 0.36f, 0.12f);

	/** 9분할 브러시. Skin 폴더의 MI_UI_<Name>을 쓰고, 텍스처 팩이 없는 환경에서는 Fallback 단색으로 그린다. */
	FSlateBrush MakeSkinBrush(const TCHAR* Name, const FVector2D& ImageSize, const FMargin& Margin, const FLinearColor& Fallback, const FLinearColor& Tint = FLinearColor::White);

	UTextBlock* MakeText(UWidgetTree& Tree, const FText& Text, int32 FontSize = 16, const FLinearColor& Color = TextColor);

	/** bPrimary는 화면마다 하나뿐인 주요 행동에만 쓴다. */
	UWarriorLambdaButton* MakeButton(UWidgetTree& Tree, const FText& Label, TFunction<void()> OnClicked, bool bPrimary = false);

	/** 루트를 화면 전체 오버레이로 두고, 가운데 테두리 두른 판 안의 세로 상자를 돌려준다. */
	UVerticalBox* MakeCenteredPanel(UWidgetTree& Tree, float BackdropOpacity = 0.f);

	/** 구역 제목과 그 아래 가는 줄 */
	UWidget* MakeHeader(UWidgetTree& Tree, const FText& Text);

	UScrollBox* MakeScrollBox(UWidgetTree& Tree, UWidget* Content);

	/** Item이 nullptr이면 EmptyLabel을 흐리게 쓴 빈 칸. OnClicked가 비어 있으면 누를 수 없는 칸. 정사각형이 아니면 가방용 그림을 쓴다. */
	UWarriorLambdaButton* MakeItemSlot(UWidgetTree& Tree, const FWarriorItemInstance* Item, const FVector2D& Size, const FText& EmptyLabel = FText::GetEmpty(),
		bool bSelected = false, TFunction<void()> OnClicked = nullptr);

	/** 이름, 등급과 부위, 스탯을 쓰고, bCompare면 같은 부위에 입은 장비(Worn)와의 차이를 스탯 옆에 적고, 그 장비를 이어 쓴다. */
	void AddItemDetails(UWidgetTree& Tree, UVerticalBox& Box, const FWarriorItemInstance& Item, bool bCompare, const FWarriorItemInstance* Worn = nullptr);

	/** 테두리 두른 막대를 Parent에 붙인다. */
	UProgressBar* AddBar(UWidgetTree& Tree, UVerticalBox& Parent, const FLinearColor& Color, const FVector2D& Size);

	/** 세로 상자에는 위아래, 가로 상자에는 좌우 여백을 두고 붙인다. */
	void AddPadded(UPanelWidget* Parent, UWidget* Child);

	/** 카드와 가방을 닫는 키: Tab, Escape */
	bool IsCloseKey(const FKeyEvent& KeyEvent);
}
