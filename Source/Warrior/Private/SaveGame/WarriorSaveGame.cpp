// Fill out your copyright notice in the Description page of Project Settings.


#include "SaveGame/WarriorSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "WarriorGameplayTags.h"

FString UWarriorSaveGame::GetDefaultSlotName()
{
	return WarriorGameplayTags::GameData_SaveGame_Slot_1.GetTag().ToString();
}

UWarriorSaveGame* UWarriorSaveGame::LoadOrCreate(const FString& SlotName)
{
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		if (UWarriorSaveGame* Loaded = Cast<UWarriorSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
		{
			return Loaded;
		}
		UE_LOG(LogTemp, Warning, TEXT("Save slot %s could not be read as UWarriorSaveGame; starting a new save"), *SlotName);
	}
	return CastChecked<UWarriorSaveGame>(UGameplayStatics::CreateSaveGameObject(StaticClass()));
}

bool UWarriorSaveGame::SaveDifficultyToSlot(EWarriorGameDifficulty Difficulty, const FString& SlotName)
{
	UWarriorSaveGame* Save = LoadOrCreate(SlotName);
	Save->SavedCurrentGameDifficulty = Difficulty;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
}
