// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/WarriorHeroController.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Dungeon/WarriorDarkness.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameModes/WarriorDungeonGameMode.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemRolling.h"
#include "Items/WarriorLoot.h"
#include "TimerManager.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"
#include "Widgets/WarriorBagWidget.h"
#include "Widgets/WarriorItemCardWidget.h"
#include "Widgets/WarriorRunHUDWidget.h"
#include "Widgets/WarriorRunResultWidget.h"
#include "Widgets/WarriorStashWidget.h"

AWarriorHeroController::AWarriorHeroController()
{
	HeroTeamID = FGenericTeamId(0);
}

FGenericTeamId AWarriorHeroController::GetGenericTeamId() const
{
	return HeroTeamID;
}
void AWarriorHeroController::DebugEquipItem(FName DefinitionName, int32 RarityIndex, int32 Seed)
{
	const AWarriorHeroCharacter* Hero = GetPawn<AWarriorHeroCharacter>();
	const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>();
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName));
	if (!Hero || !GameInstance || !Definition)
	{
		UE_LOG(LogTemp, Warning, TEXT("DebugEquipItem: no hero, game instance or definition for %s"), *DefinitionName.ToString());
		return;
	}

	const EWarriorItemRarity Rarity = static_cast<EWarriorItemRarity>(FMath::Clamp(RarityIndex, 0, static_cast<int32>(EWarriorItemRarity::Epic)));
	FRandomStream Stream(Seed);
	const FWarriorItemInstance Item = WarriorItemRolling::MakeItemInstance(*Definition, Rarity, GameInstance->GetAffixRanges(), Stream);

	UE_LOG(LogTemp, Display, TEXT("DebugEquipItem: %s %s, %d affixes"), *DefinitionName.ToString(), *UEnum::GetValueAsString(Rarity), Item.Affixes.Num());
	for (const FWarriorItemAffix& Affix : Item.Affixes)
	{
		UE_LOG(LogTemp, Display, TEXT("  %s +%.3f"), *Affix.StatTag.ToString(), Affix.Value);
	}
	const FWarriorItemInstance* WornShield = Hero->GetHeroEquipmentComponent()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield);
	const TOptional<FWarriorItemInstance> Shield = WornShield ? TOptional<FWarriorItemInstance>(*WornShield) : TOptional<FWarriorItemInstance>();
	const bool bEquipped = Hero->GetHeroEquipmentComponent()->Equip(Item);
	// 양손 무기가 밀어낸 방패를 잃지 않게 가방에, 자리가 없으면 발밑에 둔다
	if (Shield && !Hero->GetHeroEquipmentComponent()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield) && !Hero->GetHeroInventoryComponent()->AddToBag(*Shield))
	{
		AWarriorItemPickup::SpawnPickup(GetWorld(), *Shield, Hero->GetActorLocation());
	}
	UE_LOG(LogTemp, Display, TEXT("DebugEquipItem: %s"), bEquipped ? TEXT("equipped") : TEXT("rejected"));
}

void AWarriorHeroController::DebugUnequipSlot(FName SlotTagName)
{
	const AWarriorHeroCharacter* Hero = GetPawn<AWarriorHeroCharacter>();
	const FGameplayTag SlotTag = FGameplayTag::RequestGameplayTag(SlotTagName, false);
	const bool bUnequipped = Hero && SlotTag.IsValid() && Hero->GetHeroEquipmentComponent()->Unequip(SlotTag);
	UE_LOG(LogTemp, Display, TEXT("DebugUnequipSlot %s: %s"), *SlotTagName.ToString(), bUnequipped ? TEXT("unequipped") : TEXT("nothing to unequip"));
}

void AWarriorHeroController::BeginPlay()
{
	Super::BeginPlay();

	AWarriorDungeonGameMode* GameMode = GetDungeonGameMode();
	if (!IsLocalController() || !GameMode)
	{
		return;
	}
	GameMode->OnRunStateChanged.AddUObject(this, &ThisClass::HandleRunStateChanged);
	HandleRunStateChanged(GameMode->GetRunState());
}

void AWarriorHeroController::OpenItemCard(AWarriorItemPickup* Pickup)
{
	const AWarriorDungeonGameMode* GameMode = GetDungeonGameMode();
	if (!Pickup || GameplayScreen || !GameMode || GameMode->GetRunState() != EWarriorRunState::InProgress)
	{
		return;
	}
	UWarriorItemCardWidget* Card = CreateWidget<UWarriorItemCardWidget>(this);
	Card->Setup(Pickup);
	GameplayScreen = Card;
	ShowUIScreen(Card);
}

void AWarriorHeroController::ToggleBag()
{
	if (GameplayScreen)
	{
		CloseGameplayScreen();
		return;
	}
	const AWarriorDungeonGameMode* GameMode = GetDungeonGameMode();
	if (!GameMode || GameMode->GetRunState() != EWarriorRunState::InProgress)
	{
		return;
	}
	GameplayScreen = CreateWidget<UWarriorBagWidget>(this);
	ShowUIScreen(GameplayScreen);
}

void AWarriorHeroController::CloseGameplayScreen()
{
	if (!GameplayScreen)
	{
		return;
	}
	GameplayScreen->RemoveFromParent();
	GameplayScreen = nullptr;
	ReturnToGameInput();
}

void AWarriorHeroController::DebugStartRun()
{
	AWarriorDungeonGameMode* GameMode = GetDungeonGameMode();
	const bool bStarted = GameMode && GameMode->StartRun({});
	UE_LOG(LogTemp, Display, TEXT("DebugStartRun: %s"), bStarted ? TEXT("started") : TEXT("not a dungeon run in preparation"));
}

void AWarriorHeroController::DebugSpawnLoot(int32 RarityIndex)
{
	const AWarriorHeroCharacter* Hero = GetPawn<AWarriorHeroCharacter>();
	const AWarriorDungeonGameMode* GameMode = GetDungeonGameMode();
	const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>();
	if (!Hero || !GameMode || !GameInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("DebugSpawnLoot needs a hero, a dungeon game mode and a UWarriorGameInstance"));
		return;
	}

	FWarriorRarityWeights Weights;
	Weights.Common = 0.f;
	switch (static_cast<EWarriorItemRarity>(FMath::Clamp(RarityIndex, 0, static_cast<int32>(EWarriorItemRarity::Epic))))
	{
	case EWarriorItemRarity::Common:   Weights.Common = 1.f; break;
	case EWarriorItemRarity::Uncommon: Weights.Uncommon = 1.f; break;
	case EWarriorItemRarity::Rare:     Weights.Rare = 1.f; break;
	default:                           Weights.Epic = 1.f; break;
	}

	FRandomStream Stream(FMath::Rand());
	const TOptional<FWarriorItemInstance> Drop = WarriorLoot::RollDrop(1.f, Weights, GameMode->LootSettings.ItemPool, GameInstance->GetAffixRanges(), Stream);
	if (Drop.IsSet())
	{
		AWarriorItemPickup::SpawnPickup(GetWorld(), Drop.GetValue(), Hero->GetActorLocation() + Hero->GetActorForwardVector() * 150.f);
	}
}

void AWarriorHeroController::DebugExtract()
{
	if (AWarriorDungeonGameMode* GameMode = GetDungeonGameMode())
	{
		GameMode->ExtractRun();
	}
}

void AWarriorHeroController::DebugAdvanceDarkness(float Seconds)
{
	for (TActorIterator<AWarriorDarkness> It(GetWorld()); It; ++It)
	{
		It->Advance(Seconds);
		UE_LOG(LogTemp, Display, TEXT("DebugAdvanceDarkness: safe within %.1fm"), It->GetState().SafeMeters);
	}
}

AWarriorDungeonGameMode* AWarriorHeroController::GetDungeonGameMode() const
{
	return GetWorld()->GetAuthGameMode<AWarriorDungeonGameMode>();
}

void AWarriorHeroController::HandleRunStateChanged(EWarriorRunState NewState)
{
	switch (NewState)
	{
	case EWarriorRunState::Preparing:
		if (!StashScreen)
		{
			StashScreen = CreateWidget<UWarriorStashWidget>(this);
			ShowUIScreen(StashScreen);
		}
		break;

	case EWarriorRunState::InProgress:
		if (StashScreen)
		{
			StashScreen->RemoveFromParent();
			StashScreen = nullptr;
		}
		ReturnToGameInput();
		if (!RunHUD)
		{
			RunHUD = CreateWidget<UWarriorRunHUDWidget>(this);
			RunHUD->AddToViewport();
		}
		break;

	case EWarriorRunState::Extracted:
		ShowRunResult();
		break;

	case EWarriorRunState::Died:
		// 사망 연출을 보여 준 뒤 결과를 띄운다. 0 이하면 SetTimer가 아무것도 하지 않으므로 바로 띄운다.
		if (DeathResultDelay > 0.f)
		{
			GetWorldTimerManager().SetTimer(DeathResultTimer, this, &ThisClass::ShowRunResult, DeathResultDelay, false);
		}
		else
		{
			ShowRunResult();
		}
		break;
	}
}

void AWarriorHeroController::ShowRunResult()
{
	const AWarriorDungeonGameMode* GameMode = GetDungeonGameMode();
	if (!GameMode)
	{
		return;
	}
	for (TObjectPtr<UUserWidget>* Screen : { &GameplayScreen, &RunHUD })
	{
		if (*Screen)
		{
			(*Screen)->RemoveFromParent();
			*Screen = nullptr;
		}
	}

	UWarriorRunResultWidget* Result = CreateWidget<UWarriorRunResultWidget>(this);
	Result->Setup(GameMode->GetRunState() == EWarriorRunState::Extracted, GameMode->GetRunResultItems(), GameMode->GetRunResultPotions());
	ShowUIScreen(Result);
	SetPause(true);
}

void AWarriorHeroController::ShowUIScreen(UUserWidget* Screen)
{
	Screen->SetIsFocusable(true);
	Screen->AddToViewport();
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(Screen->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void AWarriorHeroController::ReturnToGameInput()
{
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}
