// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/UI/EnemyUIComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Widgets/WarriorWidgetBase.h"

void UEnemyUIComponent::RegisterEnemyDrawnWidget(UWarriorWidgetBase* InWidgetToRegister)
{
	EnemyDrawnWidgets.Add(InWidgetToRegister);
	constexpr float CheckSeconds = 0.25f;
	GetWorld()->GetTimerManager().SetTimer(ScreenWidgetTimer, this, &ThisClass::HideScreenWidgetsWhenFar, CheckSeconds, true);
}

void UEnemyUIComponent::RemoveEnemyDrawnWidgetsIfAny()
{
	if (EnemyDrawnWidgets.IsEmpty())
	{
		return;
	}

	for (UWarriorWidgetBase* DrawnWidget : EnemyDrawnWidgets)
	{
		if (DrawnWidget)
		{
			DrawnWidget->RemoveFromParent();
		}
	}
	EnemyDrawnWidgets.Empty();
	GetWorld()->GetTimerManager().ClearTimer(ScreenWidgetTimer);
}

bool UEnemyUIComponent::IsCloseEnoughForScreenWidget(float Distance)
{
	// 가장 멀리서 알아채는 거인(32m)보다 조금 넓다
	constexpr float MaxDistance = 4000.f;
	return Distance <= MaxDistance;
}

void UEnemyUIComponent::HideScreenWidgetsWhenFar()
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Hero = Player ? Player->GetPawn() : nullptr;
	const bool bShow = Hero && IsCloseEnoughForScreenWidget(Hero->GetDistanceTo(GetOwner()));
	for (UWarriorWidgetBase* DrawnWidget : EnemyDrawnWidgets)
	{
		// 머리 위 막대는 화면에 직접 붙지 않으므로 보스 막대만 걸린다
		if (DrawnWidget && DrawnWidget->IsInViewport())
		{
			DrawnWidget->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

