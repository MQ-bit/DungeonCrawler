// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/UI/PawnUIComponent.h"
#include "EnemyUIComponent.generated.h"

class UWarriorWidgetBase;
/**
 * 
 */
UCLASS()
class WARRIOR_API UEnemyUIComponent : public UPawnUIComponent
{
	GENERATED_BODY() 
	 
public:
	/** 그로기 게이지 비율. 그로기에 빠져 있는 동안은 1, 풀리면 0 */
	UPROPERTY(BlueprintAssignable)
	FOnPercentChangedDelegate OnGroggyChanged;

	UFUNCTION(BlueprintCallable)
	void RegisterEnemyDrawnWidget(UWarriorWidgetBase* InWidgetToRegister);

	UFUNCTION(BlueprintCallable)
	void RemoveEnemyDrawnWidgetsIfAny();

	static bool IsCloseEnoughForScreenWidget(float Distance);

private:
	void HideScreenWidgetsWhenFar();

	TArray<UWarriorWidgetBase*> EnemyDrawnWidgets;
	FTimerHandle ScreenWidgetTimer;
};