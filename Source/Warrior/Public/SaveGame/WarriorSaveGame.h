// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorTypes/WarriorEnumTypes.h"
#include "WarriorSaveGame.generated.h"

/**
 * 
 */
UCLASS()
class WARRIOR_API UWarriorSaveGame : public USaveGame
{
	GENERATED_BODY()
	
public:
	UPROPERTY(BlueprintReadOnly)
	EWarriorGameDifficulty SavedCurrentGameDifficulty;

	UPROPERTY(SaveGame)
	TArray<FWarriorItemInstance> StashItems;

	UPROPERTY(SaveGame)
	int32 Gold = 0;

	UPROPERTY(SaveGame)
	TMap<EWarriorPotionType, int32> StashPotions;

	static FString GetDefaultSlotName();

	/** 슬롯에 세이브가 없거나 읽지 못하면 새 세이브를 돌려준다. */
	static UWarriorSaveGame* LoadOrCreate(const FString& SlotName);

	/** 기존 세이브를 불러와 난이도만 바꿔 저장하므로 창고가 남는다. */
	static bool SaveDifficultyToSlot(EWarriorGameDifficulty Difficulty, const FString& SlotName);
};