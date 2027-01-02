#include "Widgets/WarriorUIHelpers.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Input/Events.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemDisplay.h"
#include "Materials/Material.h"
#include "Widgets/WarriorLambdaButton.h"

namespace
{
	const FLinearColor PanelFallback(0.008f, 0.007f, 0.006f, 0.95f);
	const FLinearColor SlotFallback(0.02f, 0.018f, 0.016f);
	const FLinearColor BronzeFallback(0.13f, 0.10f, 0.08f);

	void AddFill(UOverlay& Overlay, UWidget* Child, const FMargin& Padding = FMargin(0.f))
	{
		UOverlaySlot* ChildSlot = Overlay.AddChildToOverlay(Child);
		ChildSlot->SetHorizontalAlignment(HAlign_Fill);
		ChildSlot->SetVerticalAlignment(VAlign_Fill);
		ChildSlot->SetPadding(Padding);
	}

	/** UImage는 브러시 크기만큼 자리를 차지해서, 모서리 배율로 쓰는 ImageSize 아래로 판이 줄지 않는다. */
	UBorder* MakeFrame(UWidgetTree& Tree, const FSlateBrush& Brush)
	{
		UBorder* Frame = Tree.ConstructWidget<UBorder>();
		Frame->SetBrush(Brush);
		Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
		return Frame;
	}

	UImage* MakeColorImage(UWidgetTree& Tree, const FLinearColor& Color)
	{
		UImage* Image = Tree.ConstructWidget<UImage>();
		Image->SetColorAndOpacity(Color);
		return Image;
	}

	FButtonStyle MakeButtonStyle(const FSlateBrush& Normal, const FSlateBrush& Hovered, const FSlateBrush& Pressed, const FSlateBrush& Disabled)
	{
		return FButtonStyle().SetNormal(Normal).SetHovered(Hovered).SetPressed(Pressed).SetDisabled(Disabled)
			.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f, 1.f, 0.f, -1.f));
	}
}

namespace WarriorUI
{
	FSlateBrush MakeSkinBrush(const TCHAR* Name, const FVector2D& ImageSize, const FMargin& Margin, const FLinearColor& Fallback, const FLinearColor& Tint)
	{
		FSlateBrush Brush;
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/DungeonCrawler/UI/Skin/MI_UI_%s.MI_UI_%s"), Name, Name));
		UTexture* Texture = nullptr;
		UTexture* DefaultTexture = nullptr;
		// 덮어쓴 텍스처가 없으면 부모 머티리얼의 기본 텍스처가 그대로 나온다
		if (Material && Material->GetTextureParameterValue(TEXT("Skin"), Texture)
			&& Material->GetMaterial()->GetTextureParameterValue(TEXT("Skin"), DefaultTexture) && Texture != DefaultTexture)
		{
			// UI에서만 쓰는 텍스처는 화면 크기를 알 수 없어 처음 몇 초 동안 흐린 밉으로 나온다
			Texture->SetForceMipLevelsToBeResident(600.f);
			Brush.SetResourceObject(Material);
			Brush.ImageSize = ImageSize;
			Brush.Margin = Margin;
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.TintColor = FSlateColor(Tint);
			return Brush;
		}
		Brush.DrawAs = Fallback.A > 0.f ? ESlateBrushDrawType::Image : ESlateBrushDrawType::NoDrawType;
		Brush.TintColor = FSlateColor(Fallback * Tint);
		return Brush;
	}

	UTextBlock* MakeText(UWidgetTree& Tree, const FText& Text, int32 FontSize, const FLinearColor& Color)
	{
		UTextBlock* Block = Tree.ConstructWidget<UTextBlock>();
		Block->SetText(Text);
		Block->SetColorAndOpacity(FSlateColor(Color));
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = FontSize;
		Font.TypefaceFontName = TEXT("Regular");
		Block->SetFont(Font);
		return Block;
	}

	UWarriorLambdaButton* MakeButton(UWidgetTree& Tree, const FText& Label, TFunction<void()> OnClicked, bool bPrimary)
	{
		const FVector2D ImageSize = bPrimary ? FVector2D(170.f, 85.f) : FVector2D(340.f, 85.f);
		const FMargin Margin = bPrimary ? FMargin(0.09f, 0.18f) : FMargin(0.022f, 0.088f);
		const TCHAR* Normal = bPrimary ? TEXT("ButtonPrimary") : TEXT("Button");
		const TCHAR* Hovered = bPrimary ? TEXT("ButtonPrimaryHover") : TEXT("ButtonHover");
		const FLinearColor Fallback = bPrimary ? FLinearColor(0.09f, 0.01f, 0.008f) : FLinearColor(0.03f, 0.026f, 0.023f);

		UWarriorLambdaButton* Button = Tree.ConstructWidget<UWarriorLambdaButton>();
		Button->OnClickedNative = MoveTemp(OnClicked);
		Button->SetStyle(MakeButtonStyle(
			MakeSkinBrush(Normal, ImageSize, Margin, Fallback),
			MakeSkinBrush(Hovered, ImageSize, Margin, Fallback * 2.f),
			MakeSkinBrush(Normal, ImageSize, Margin, Fallback, FLinearColor(0.6f, 0.6f, 0.6f)),
			MakeSkinBrush(Normal, ImageSize, Margin, Fallback, FLinearColor(0.35f, 0.35f, 0.35f))));

		UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->AddChild(MakeText(Tree, Label, bPrimary ? 20 : 15)));
		LabelSlot->SetPadding(bPrimary ? FMargin(48.f, 12.f) : FMargin(18.f, 7.f));
		LabelSlot->SetHorizontalAlignment(HAlign_Center);
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		return Button;
	}

	UVerticalBox* MakeCenteredPanel(UWidgetTree& Tree, float BackdropOpacity)
	{
		UOverlay* Root = Tree.ConstructWidget<UOverlay>();
		Tree.RootWidget = Root;
		if (BackdropOpacity > 0.f)
		{
			AddFill(*Root, MakeColorImage(Tree, FLinearColor(0.f, 0.f, 0.f, BackdropOpacity)));
		}

		UOverlay* Panel = Tree.ConstructWidget<UOverlay>();
		UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel);
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Center);

		const FVector2D ImageSize(1024.f, 512.f);
		AddFill(*Panel, MakeFrame(Tree, MakeSkinBrush(TEXT("PanelBack"), ImageSize, FMargin(0.03f, 0.06f), PanelFallback)));
		AddFill(*Panel, MakeFrame(Tree, MakeSkinBrush(TEXT("PanelFrame"), ImageSize, FMargin(0.14f, 0.28f), FLinearColor::Transparent)));

		UVerticalBox* Content = Tree.ConstructWidget<UVerticalBox>();
		AddFill(*Panel, Content, FMargin(44.f, 36.f));
		return Content;
	}

	UWidget* MakeHeader(UWidgetTree& Tree, const FText& Text)
	{
		USizeBox* Line = Tree.ConstructWidget<USizeBox>();
		Line->SetHeightOverride(2.f);
		Line->SetContent(MakeColorImage(Tree, BronzeFallback));

		UVerticalBox* Header = Tree.ConstructWidget<UVerticalBox>();
		Header->AddChildToVerticalBox(MakeText(Tree, Text, 20));
		Header->AddChildToVerticalBox(Line)->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
		return Header;
	}

	UScrollBox* MakeScrollBox(UWidgetTree& Tree, UWidget* Content)
	{
		UScrollBox* Scroll = Tree.ConstructWidget<UScrollBox>();
		const FSlateColorBrush Thumb(BronzeFallback);
		const FSlateColorBrush DraggedThumb(BronzeFallback * 2.f);
		Scroll->SetWidgetBarStyle(FScrollBarStyle(Scroll->GetWidgetBarStyle()).SetNormalThumbImage(Thumb).SetHoveredThumbImage(DraggedThumb).SetDraggedThumbImage(DraggedThumb));
		Scroll->SetScrollbarThickness(FVector2D(5.f, 5.f));
		Scroll->AddChild(Content);
		return Scroll;
	}

	UWarriorLambdaButton* MakeItemSlot(UWidgetTree& Tree, const FWarriorItemInstance* Item, const FVector2D& Size, const FText& EmptyLabel, bool bSelected, TFunction<void()> OnClicked)
	{
		UOverlay* Layers = Tree.ConstructWidget<UOverlay>();
		const UWarriorItemDefinition* Definition = Item ? UWarriorItemDefinition::LoadDefinition(Item->DefinitionId) : nullptr;
		const bool bRarityTint = Item && Item->Rarity != EWarriorItemRarity::Common;
		if (bRarityTint)
		{
			AddFill(*Layers, MakeColorImage(Tree, WarriorItemDisplay::GetRarityColor(Item->Rarity).CopyWithNewOpacity(0.10f)), FMargin(4.f));
		}
		if (bSelected)
		{
			AddFill(*Layers, MakeColorImage(Tree, TextColor.CopyWithNewOpacity(0.22f)), FMargin(4.f));
		}

		UTexture2D* Icon = Definition && Size.X != Size.Y ? Definition->BagIcon.LoadSynchronous() : nullptr;
		if (!Icon && Definition)
		{
			Icon = Definition->Icon.LoadSynchronous();
		}
		if (Icon)
		{
			UImage* IconImage = Tree.ConstructWidget<UImage>();
			IconImage->SetBrushFromTexture(Icon, true);
			UScaleBox* IconScale = Tree.ConstructWidget<UScaleBox>();
			IconScale->SetStretch(EStretch::ScaleToFit);
			IconScale->SetContent(IconImage);
			AddFill(*Layers, IconScale, FMargin(Size.GetMin() * 0.09f));
		}
		else
		{
			UTextBlock* Label = MakeText(Tree, Item ? WarriorItemDisplay::GetItemName(*Item) : EmptyLabel, 14,
				Item ? WarriorItemDisplay::GetRarityColor(Item->Rarity) : DimTextColor);
			Label->SetAutoWrapText(true);
			Label->SetJustification(ETextJustify::Center);
			UOverlaySlot* LabelSlot = Layers->AddChildToOverlay(Label);
			LabelSlot->SetHorizontalAlignment(HAlign_Fill);
			LabelSlot->SetVerticalAlignment(VAlign_Center);
			LabelSlot->SetPadding(FMargin(6.f));
		}

		const FVector2D FrameSize(96.f, 96.f);
		const FMargin FrameMargin(0.07f);
		AddFill(*Layers, MakeFrame(Tree, bRarityTint
			? MakeSkinBrush(TEXT("SlotFrameBright"), FrameSize, FrameMargin, FLinearColor::Transparent, WarriorItemDisplay::GetRarityColor(Item->Rarity))
			: MakeSkinBrush(TEXT("SlotFrame"), FrameSize, FrameMargin, FLinearColor::Transparent)));

		USizeBox* Box = Tree.ConstructWidget<USizeBox>();
		Box->SetWidthOverride(Size.X);
		Box->SetHeightOverride(Size.Y);
		Box->SetContent(Layers);

		const FSlateBrush Back = MakeSkinBrush(TEXT("SlotBack"), FrameSize, FMargin(0.f), SlotFallback, FLinearColor(0.55f, 0.55f, 0.55f));
		const FSlateBrush HoveredBack = MakeSkinBrush(TEXT("SlotBack"), FrameSize, FMargin(0.f), SlotFallback * 2.f);
		UWarriorLambdaButton* Button = Tree.ConstructWidget<UWarriorLambdaButton>();
		Button->SetStyle(MakeButtonStyle(Back, HoveredBack, Back, Back));
		Button->SetVisibility(OnClicked ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
		Button->OnClickedNative = MoveTemp(OnClicked);
		Cast<UButtonSlot>(Button->AddChild(Box))->SetPadding(FMargin(0.f));
		return Button;
	}

	void AddItemDetails(UWidgetTree& Tree, UVerticalBox& Box, const FWarriorItemInstance& Item, bool bCompare, const FWarriorItemInstance* Worn)
	{
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
		UTextBlock* Name = MakeText(Tree, WarriorItemDisplay::GetItemName(Item), 22, WarriorItemDisplay::GetRarityColor(Item.Rarity));
		Name->SetAutoWrapText(true);
		AddPadded(&Box, Name);
		AddPadded(&Box, MakeText(Tree, Definition
			? FText::Format(INVTEXT("{0} {1}   {2}×{3}칸"), WarriorItemDisplay::GetRarityName(Item.Rarity), WarriorItemDisplay::GetSlotName(Definition->SlotTag),
				Definition->BagSize.X, Definition->BagSize.Y)
			: WarriorItemDisplay::GetRarityName(Item.Rarity), 14, DimTextColor));
		UVerticalBox* Stats = Tree.ConstructWidget<UVerticalBox>();
		for (const FWarriorStatLine& Line : WarriorItemDisplay::GetStatLines(Item, bCompare ? Worn : nullptr))
		{
			UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
			Row->AddChildToHorizontalBox(MakeText(Tree, Line.Text));
			Row->AddChildToHorizontalBox(MakeText(Tree, Line.Change, 16, Line.bBetter ? BetterColor : WarningColor))->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
			Stats->AddChildToVerticalBox(Row);
		}
		AddPadded(&Box, Stats);
		if (!bCompare)
		{
			return;
		}

		Box.AddChildToVerticalBox(MakeHeader(Tree, INVTEXT("입은 장비")))->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
		if (Worn)
		{
			AddPadded(&Box, MakeText(Tree, WarriorItemDisplay::GetItemName(*Worn), 16, WarriorItemDisplay::GetRarityColor(Worn->Rarity)));
			AddPadded(&Box, MakeText(Tree, WarriorItemDisplay::DescribeStats(*Worn), 14));
		}
		else
		{
			AddPadded(&Box, MakeText(Tree, INVTEXT("없음"), 16, DimTextColor));
		}
	}

	UProgressBar* AddBar(UWidgetTree& Tree, UVerticalBox& Parent, const FLinearColor& Color, const FVector2D& Size)
	{
		UProgressBar* Bar = Tree.ConstructWidget<UProgressBar>();
		FProgressBarStyle Style = Bar->GetWidgetStyle();
		Style.SetBackgroundImage(FSlateColorBrush(FLinearColor(0.005f, 0.004f, 0.004f)));
		Style.SetFillImage(MakeSkinBrush(TEXT("BarFill"), FVector2D(512.f, 32.f), FMargin(0.f), FLinearColor::White));
		Bar->SetWidgetStyle(Style);
		Bar->SetFillColorAndOpacity(Color);

		UOverlay* Layers = Tree.ConstructWidget<UOverlay>();
		AddFill(*Layers, MakeFrame(Tree, MakeSkinBrush(TEXT("BarFrame"), FVector2D(Size.Y * 16.f, Size.Y), FMargin(0.018f, 0.28f), BronzeFallback)));
		AddFill(*Layers, Bar, FMargin(Size.Y * 0.2f));

		USizeBox* Box = Tree.ConstructWidget<USizeBox>();
		Box->SetWidthOverride(Size.X);
		Box->SetHeightOverride(Size.Y);
		Box->SetContent(Layers);
		UVerticalBoxSlot* BarSlot = Parent.AddChildToVerticalBox(Box);
		BarSlot->SetHorizontalAlignment(HAlign_Left);
		BarSlot->SetPadding(FMargin(0.f, 2.f));
		return Bar;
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
