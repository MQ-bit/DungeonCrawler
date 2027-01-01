// Fill out your copyright notice in the Description page of Project Settings.


#include "SaveGame/WarriorSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "WarriorGameplayTags.h"

namespace
{
	// GameplayStatics.cpp의 UE_SAVEGAME_FILE_TYPE_TAG. 엔진은 이 태그가 없으면 옛 형식으로 보고 읽다가, 깨진 파일에서 FName 길이 assert로 죽는다
	constexpr int32 SaveGameFileTypeTag = 0x53415647;

	bool HasSaveGameFileTag(const TArray<uint8>& Bytes)
	{
		int32 Tag = 0;
		if (Bytes.Num() >= static_cast<int32>(sizeof(Tag)))
		{
			FMemory::Memcpy(&Tag, Bytes.GetData(), sizeof(Tag));
		}
		return Tag == SaveGameFileTypeTag;
	}
}

FString UWarriorSaveGame::GetDefaultSlotName()
{
	return WarriorGameplayTags::GameData_SaveGame_Slot_1.GetTag().ToString();
}

UWarriorSaveGame* UWarriorSaveGame::LoadOrCreate(const FString& SlotName)
{
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		TArray<uint8> Bytes;
		if (UGameplayStatics::LoadDataFromSlot(Bytes, SlotName, 0) && HasSaveGameFileTag(Bytes))
		{
			if (UWarriorSaveGame* Loaded = Cast<UWarriorSaveGame>(UGameplayStatics::LoadGameFromMemory(Bytes)))
			{
				return Loaded;
			}
		}

		// 다음 저장이 이 슬롯을 덮어쓰기 전에 원본을 남긴다
		const FString BackupSlot = FString::Printf(TEXT("%s.corrupt-%s"), *SlotName, *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")));
		const bool bKept = Bytes.Num() > 0 && UGameplayStatics::SaveDataToSlot(Bytes, BackupSlot, 0);
		UE_LOG(LogTemp, Error, TEXT("Save slot %s could not be read; %s. Starting a new save"), *SlotName,
			bKept ? *FString::Printf(TEXT("kept a copy in slot %s"), *BackupSlot) : TEXT("could not keep a copy"));
	}
	UWarriorSaveGame* NewSave = CastChecked<UWarriorSaveGame>(UGameplayStatics::CreateSaveGameObject(StaticClass()));
	NewSave->Gold = StartingGold;
	return NewSave;
}

bool UWarriorSaveGame::SaveDifficultyToSlot(EWarriorGameDifficulty Difficulty, const FString& SlotName)
{
	UWarriorSaveGame* Save = LoadOrCreate(SlotName);
	Save->SavedCurrentGameDifficulty = Difficulty;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
}

bool UWarriorSaveGame::SaveControlHintsSeenToSlot(const FString& SlotName)
{
	UWarriorSaveGame* Save = LoadOrCreate(SlotName);
	Save->bControlHintsSeen = true;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
}
