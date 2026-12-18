// Fill out your copyright notice in the Description page of Project Settings.


#include "WarriorGameInstance.h"
#include "MoviePlayer.h"
#include "WarriorGameplayTags.h"
#include "Items/WarriorStash.h"
#include "SaveGame/WarriorSaveGame.h"

namespace
{
	FWarriorAffixRangeRow MakeAffixRange(const FGameplayTag& StatTag, float MinValue, float MaxValue)
	{
		FWarriorAffixRangeRow Row;
		Row.StatTag = StatTag;
		Row.MinValue = MinValue;
		Row.MaxValue = MaxValue;
		return Row;
	}
}

UWarriorGameInstance::UWarriorGameInstance()
{
	// 이동 속도와 공격 속도는 비율이다 (0.03 = +3%).
	AffixRanges = {
		MakeAffixRange(WarriorGameplayTags::Stat_MaxHealth, 5.f, 20.f),
		MakeAffixRange(WarriorGameplayTags::Stat_AttackPower, 1.f, 5.f),
		MakeAffixRange(WarriorGameplayTags::Stat_DefensePower, 2.f, 10.f),
		MakeAffixRange(WarriorGameplayTags::Stat_MovementSpeed, 0.02f, 0.06f),
		MakeAffixRange(WarriorGameplayTags::Stat_AttackSpeed, 0.03f, 0.08f)
	};
}

void UWarriorGameInstance::Init()
{
	Super::Init();

	FCoreUObjectDelegates::PreLoadMap.AddUObject(this,&ThisClass::OnPreLoadMap);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this,&ThisClass::OnDestinationWorldLoaded);
}

void UWarriorGameInstance::OnPreLoadMap(const FString& MapName)
{
	FLoadingScreenAttributes LoadingScreenAttributes;
	LoadingScreenAttributes.bAutoCompleteWhenLoadingCompletes = true;
	LoadingScreenAttributes.MinimumLoadingScreenDisplayTime = 2.f;
	LoadingScreenAttributes.WidgetLoadingScreen = FLoadingScreenAttributes::NewTestLoadingScreenWidget();

	GetMoviePlayer()->SetupLoadingScreen(LoadingScreenAttributes);
}

void UWarriorGameInstance::OnDestinationWorldLoaded(UWorld* LoadedWorld)
{
	GetMoviePlayer()->StopMovie();
}

TSoftObjectPtr<UWorld> UWarriorGameInstance::GetGameLevelByTag(FGameplayTag InTag) const
{
	for (const FWarriorGameLevelSet& GameLevelSet : GameLevelSets)
	{
		if(!GameLevelSet.IsValid()) continue;

		if (GameLevelSet.LevelTag == InTag)
		{
			return GameLevelSet.Level;
		}
	}

	return TSoftObjectPtr<UWorld>();
}

UWarriorStash* UWarriorGameInstance::GetStash()
{
	if (!Stash)
	{
		Stash = NewObject<UWarriorStash>(this);
		Stash->LoadFromSlot(UWarriorSaveGame::GetDefaultSlotName());
	}
	return Stash;
}
