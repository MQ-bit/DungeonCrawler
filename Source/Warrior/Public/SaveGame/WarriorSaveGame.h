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
	EWarriorGameDifficulty SavedCurrentGameDifficulty = EWarriorGameDifficulty::Easy;

	UPROPERTY(SaveGame)
	TArray<FWarriorItemInstance> StashItems;

	/** 새 세이브에만 넣는다. Gold 기본값을 0으로 둬야 저장된 0이 덮이지 않는다. */
	static constexpr int32 StartingGold = 100;

	UPROPERTY(SaveGame)
	int32 Gold = 0;

	UPROPERTY(SaveGame)
	TMap<EWarriorPotionType, int32> StashPotions;

	/** 첫 판 조작 안내를 끝까지 보았는지 */
	UPROPERTY(SaveGame)
	bool bControlHintsSeen = false;

	static FString GetDefaultSlotName();

	/** 슬롯에 세이브가 없거나 읽지 못하면 새 세이브를 돌려준다. */
	static UWarriorSaveGame* LoadOrCreate(const FString& SlotName);

	/** 기존 세이브를 불러와 난이도만 바꿔 저장하므로 창고가 남는다. */
	static bool SaveDifficultyToSlot(EWarriorGameDifficulty Difficulty, const FString& SlotName);

	static bool SaveControlHintsSeenToSlot(const FString& SlotName);
};