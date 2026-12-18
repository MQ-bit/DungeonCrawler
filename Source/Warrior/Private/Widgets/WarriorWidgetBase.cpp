// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/WarriorWidgetBase.h"
#include "Interfaces/PawnUIInterface.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Components/UI/EnemyUIComponent.h"

void UWarriorWidgetBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IPawnUIInterface* PawnUIInterface = Cast<IPawnUIInterface>(GetOwningPlayerPawn()))
	{
		if (UHeroUIComponent* HeroUIComponent = PawnUIInterface->GetHeroUIComponent())
		{
			BP_OnOwningHeroUIComponentInitialized(HeroUIComponent);
		}
	}
}

void UWarriorWidgetBase::InitEnemyCreatedWidget(AActor* OwningEnemyActor)
{
	if (IPawnUIInterface* PawnUIInterface = Cast<IPawnUIInterface>(OwningEnemyActor))
	{
		UEnemyUIComponent* EnemyUIComponent = PawnUIInterface->GetEnemyUIComponent();
		if (!EnemyUIComponent)
		{
			return;
		}

		BP_OnOwningEnemyUIComponentInitialized(EnemyUIComponent);

		// 교전할 때 만들어지는 보스 체력 막대는 시작 체력 방송을 이미 놓쳤으므로 현재 값을 한 번 보낸다
		if (const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwningEnemyActor))
		{
			const float MaxHealth = ASC->GetNumericAttribute(UWarriorAttributeSet::GetMaxHealthAttribute());
			EnemyUIComponent->OnCurrentHealthChanged.Broadcast(MaxHealth > 0.f ? ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentHealthAttribute()) / MaxHealth : 0.f);
		}
	}
}
