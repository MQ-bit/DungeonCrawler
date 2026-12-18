// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "DataAssets/StartUpData/DataAsset_StartUpDataBase.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorTypes/WarriorStructTypes.h"
#include "AbilitySystem/Abilities/WarriorHeroGameplayAbility.h"
#include "DataAsset_HeroStartUpData.generated.h"


/**
 * 
 */
UCLASS()
class WARRIOR_API UDataAsset_HeroStartUpData : public UDataAsset_StartUpDataBase
{
	GENERATED_BODY()

public:
	virtual void GiveToAbilitySystemComponent(UWarriorAbilitySystemComponent* InASCToGive, int32 ApplyLevel = 1) override;

	FGameplayTag GetClassTag() const { return ClassTag; }
	const TArray<FWarriorItemInstance>& GetStartingLoadout() const { return StartingLoadout; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Class", meta = (Categories = "Class"))
	FGameplayTag ClassTag;

	// shortcut: ② 출정 준비가 장비 목록을 넘기기 전까지 쓰는 직업별 시작 장비
	UPROPERTY(EditDefaultsOnly, Category = "Class")
	TArray<FWarriorItemInstance> StartingLoadout;

	UPROPERTY(EditDefaultsOnly, Category = "StartUpData", meta = (TitleProperty = "InputTag"))
	TArray<FWarriorHeroAbilitySet> HeroStartUpAbilitySets;
	
};
