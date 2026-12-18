// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GenericTeamAgentInterface.h"
#include "WarriorHeroController.generated.h"

/**
 * 
 */
UCLASS()
class WARRIOR_API AWarriorHeroController : public APlayerController, public IGenericTeamAgentInterface

{
	GENERATED_BODY()
public:
	AWarriorHeroController();

	//~ Begin IGenericTeamAgentInterface Interface.
	virtual FGenericTeamId GetGenericTeamId() const override;

	/** 예: DebugEquipItem DA_Item_Helm_Test 3 7 (등급 0=일반 ~ 3=영웅, 같은 시드면 같은 옵션) */
	UFUNCTION(Exec)
	void DebugEquipItem(FName DefinitionName, int32 RarityIndex, int32 Seed);

	/** 예: DebugUnequipSlot Item.Slot.Head */
	UFUNCTION(Exec)
	void DebugUnequipSlot(FName SlotTagName);
	//~ End IGenericTeamAgentInterface Interface

private:
	FGenericTeamId HeroTeamID;
	
};
