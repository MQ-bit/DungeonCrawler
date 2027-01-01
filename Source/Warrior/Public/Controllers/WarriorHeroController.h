// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GenericTeamAgentInterface.h"
#include "WarriorHeroController.generated.h"

class AWarriorDungeonGameMode;
class AWarriorItemPickup;
class UUserWidget;
enum class EWarriorRunState : uint8;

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

	/** 던전 판이 진행 중이고 카드나 가방이 열려 있지 않을 때만 연다. */
	void OpenItemCard(AWarriorItemPickup* Pickup);

	void ToggleBag();

	/** 카드나 가방을 닫고 게임 입력으로 돌린다. */
	void CloseGameplayScreen();

	/** 창고 화면 없이 빈 장비로 출정한다. */
	UFUNCTION(Exec)
	void DebugStartRun();

	/** 예: DebugSpawnLoot 2 (등급 0=일반 ~ 3=영웅). 주인공 앞에 떨어뜨린다. */
	UFUNCTION(Exec)
	void DebugSpawnLoot(int32 RarityIndex);

	UFUNCTION(Exec)
	void DebugExtract();

	/** 예: DebugAdvanceDarkness 150. 밀려오는 어둠의 시간을 앞당긴다(초). */
	UFUNCTION(Exec)
	void DebugAdvanceDarkness(float Seconds);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	float DeathResultDelay = 3.f;

private:
	AWarriorDungeonGameMode* GetDungeonGameMode() const;
	void HandleRunStateChanged(EWarriorRunState NewState);
	void ShowRunResult();
	void ShowUIScreen(UUserWidget* Screen);
	void ReturnToGameInput();

	FGenericTeamId HeroTeamID;

	/** 카드나 가방. 한 번에 하나만 연다. */
	UPROPERTY()
	TObjectPtr<UUserWidget> GameplayScreen;

	UPROPERTY()
	TObjectPtr<UUserWidget> StashScreen;

	UPROPERTY()
	TObjectPtr<UUserWidget> RunHUD;

	FTimerHandle DeathResultTimer;
	
};
