#include "Widgets/WarriorLeaveRunPrompt.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameModes/WarriorDungeonGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorLambdaButton.h"
#include "Widgets/WarriorUIHelpers.h"

bool UWarriorLeaveRunPrompt::AskIfRunInProgress(UUserWidget* Asker, bool bQuitGame)
{
	const AWarriorDungeonGameMode* GameMode = Asker ? Asker->GetWorld()->GetAuthGameMode<AWarriorDungeonGameMode>() : nullptr;
	if (!GameMode || GameMode->GetRunState() != EWarriorRunState::InProgress)
	{
		return false;
	}
	UWarriorLeaveRunPrompt* Prompt = CreateWidget<UWarriorLeaveRunPrompt>(Asker->GetOwningPlayer());
	Prompt->bQuitsGame = bQuitGame;
	constexpr int32 AbovePauseScreen = 10;
	Prompt->AddToViewport(AbovePauseScreen);
	return true;
}

void UWarriorLeaveRunPrompt::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	UVerticalBox* Panel = WarriorUI::MakeCenteredPanel(Tree, 0.6f);
	Panel->AddChildToVerticalBox(WarriorUI::MakeText(Tree, INVTEXT("지금 나가면 들고 온 장비와 주운 것을 모두 잃습니다"), 22))->SetHorizontalAlignment(HAlign_Center);

	UHorizontalBox* Buttons = Tree.ConstructWidget<UHorizontalBox>();
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("계속 탐험하기"), [this]() { RemoveFromParent(); }, true));
	WarriorUI::AddPadded(Buttons, WarriorUI::MakeButton(Tree, INVTEXT("잃고 나가기"), [this]() { Leave(); }));
	UVerticalBoxSlot* ButtonsSlot = Panel->AddChildToVerticalBox(Buttons);
	ButtonsSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonsSlot->SetPadding(FMargin(0.f, 24.f, 0.f, 0.f));
}

void UWarriorLeaveRunPrompt::Leave() const
{
	if (bQuitsGame)
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}
	else if (const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>())
	{
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, GameInstance->GetGameLevelByTag(WarriorGameplayTags::GameData_Level_MainMenuMap));
	}
}
