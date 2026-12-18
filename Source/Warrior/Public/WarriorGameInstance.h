// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorGameInstance.generated.h"

class UWarriorStash;


USTRUCT(BlueprintType)
struct FWarriorGameLevelSet
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly,meta = (Categories = "GameData.Level"))
	FGameplayTag LevelTag;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> Level;

	bool IsValid() const
	{
		return LevelTag.IsValid() && !Level.IsNull();
	}


};
/**
 * 
 */
UCLASS()
class WARRIOR_API UWarriorGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UWarriorGameInstance();

	virtual void Init() override;

protected:
	virtual void OnPreLoadMap(const FString& MapName);
	virtual void OnDestinationWorldLoaded(UWorld* LoadedWorld);

	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly)
	TArray<FWarriorGameLevelSet> GameLevelSets;

	// shortcut: 에셋 단계 전까지 옵션 범위를 C++ 기본값으로 둔다. 기획 조정이 잦아지면 DataTable로
	UPROPERTY(EditDefaultsOnly, Category = "Items")
	TArray<FWarriorAffixRangeRow> AffixRanges;

public:
	UFUNCTION(BlueprintPure, meta =(GameplayTagFilter = "GameData.Level"))
	TSoftObjectPtr<UWorld> GetGameLevelByTag(FGameplayTag InTag) const;

	const TArray<FWarriorAffixRangeRow>& GetAffixRanges() const { return AffixRanges; }

	/** 처음 부를 때 만들고 기본 세이브 슬롯에서 불러온다. */
	UWarriorStash* GetStash();

private:
	UPROPERTY(Transient)
	TObjectPtr<UWarriorStash> Stash;

};
