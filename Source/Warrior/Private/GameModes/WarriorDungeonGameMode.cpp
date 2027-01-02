#include "GameModes/WarriorDungeonGameMode.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/UI/EnemyUIComponent.h"
#include "Dungeon/WarriorDarkness.h"
#include "Dungeon/WarriorDungeonBuilder.h"
#include "Dungeon/WarriorDungeonEnemySpawner.h"
#include "Dungeon/WarriorExtractionZone.h"
#include "Dungeon/WarriorTreasureChest.h"
#include "EngineUtils.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorStash.h"
#include "WarriorFunctionLibrary.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"

AWarriorDungeonGameMode::AWarriorDungeonGameMode()
{
	for (const TCHAR* Name : { TEXT("DA_Item_Helm_Leather"), TEXT("DA_Item_Helm_Iron"), TEXT("DA_Item_Chest_Padded"), TEXT("DA_Item_Chest_Plate"),
		TEXT("DA_Item_Hands_Leather"), TEXT("DA_Item_Hands_Iron"), TEXT("DA_Item_Legs_Leather"), TEXT("DA_Item_Legs_Chain"),
		TEXT("DA_Item_Helm_Cloth"), TEXT("DA_Item_Chest_Cloth"), TEXT("DA_Item_Hands_Cloth"), TEXT("DA_Item_Legs_Cloth"),
		TEXT("DA_Item_Sword"), TEXT("DA_Item_Axe_Heavy"), TEXT("DA_Item_Axe_Swift"), TEXT("DA_Item_Greatsword"), TEXT("DA_Item_GreatAxe"),
		TEXT("DA_Item_Spear_Short"), TEXT("DA_Item_Spear_Long"),
		TEXT("DA_Item_Shield_Round"), TEXT("DA_Item_Shield_Runes"), TEXT("DA_Item_Shield_Eagle"), TEXT("DA_Item_Shield_Viking"), TEXT("DA_Item_Shield_Star") })
	{
		LootSettings.ItemPool.Emplace(UWarriorItemDefinition::ItemAssetType, Name);
	}

	auto AddDropChance = [this](const TCHAR* ClassPath, float Chance)
	{
		LootSettings.DropChanceByEnemyClass.Add(TSoftClassPtr<AWarriorEnemyCharacter>(FSoftObjectPath(ClassPath)), Chance);
	};
	AddDropChance(TEXT("/Game/DungeonCrawler/Characters/Enemies/Gruntling/Guardian/BP_Gruntling_Guardian.BP_Gruntling_Guardian_C"), 0.15f);
	AddDropChance(TEXT("/Game/DungeonCrawler/Characters/Enemies/Gruntling/Glaicer/BP_Gruntling_Glacer.BP_Gruntling_Glacer_C"), 0.25f);
	AddDropChance(TEXT("/Game/DungeonCrawler/Characters/Enemies/FrostGiant/BP_FrostGiant.BP_FrostGiant_C"), 1.f);

	auto MakeWeights = [](float Common, float Uncommon, float Rare, float Epic)
	{
		FWarriorRarityWeights Weights;
		Weights.Common = Common;
		Weights.Uncommon = Uncommon;
		Weights.Rare = Rare;
		Weights.Epic = Epic;
		return Weights;
	};
	LootSettings.RarityWeightsByZone.Add(EWarriorDungeonZone::Shallow, MakeWeights(70.f, 25.f, 5.f, 0.f));
	LootSettings.RarityWeightsByZone.Add(EWarriorDungeonZone::Middle, MakeWeights(50.f, 35.f, 13.f, 2.f));
	LootSettings.RarityWeightsByZone.Add(EWarriorDungeonZone::Deep, MakeWeights(30.f, 40.f, 24.f, 6.f));
	LootSettings.RareWeightScaleByDifficulty = { { EWarriorGameDifficulty::Easy, 1.f }, { EWarriorGameDifficulty::Normal, 1.5f },
		{ EWarriorGameDifficulty::Hard, 2.f }, { EWarriorGameDifficulty::Challenge, 3.f } };
}

void AWarriorDungeonGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	EWarriorGameDifficulty SavedGameDifficulty;
	if (UWarriorFunctionLibrary::TryLoadSavedGameDifficulty(SavedGameDifficulty))
	{
		CurrentGameDifficulty = SavedGameDifficulty;
	}
}

void AWarriorDungeonGameMode::StartPlay()
{
	Super::StartPlay();

	if (bStartRunOnBeginPlay)
	{
		StartRun({});
	}
}

bool AWarriorDungeonGameMode::IsDungeonReady() const
{
	const TActorIterator<AWarriorDungeonBuilder> Builder(GetWorld());
	return !Builder || Builder->IsReady();
}

bool AWarriorDungeonGameMode::StartRun(TConstArrayView<FGuid> LoadoutItemIds)
{
	if (RunState != EWarriorRunState::Preparing || !IsDungeonReady())
	{
		return false;
	}

	AWarriorHeroCharacter* Hero = FindHero();
	UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>();
	if (!Hero || !GameInstance)
	{
		UE_LOG(LogTemp, Warning, TEXT("StartRun needs a hero and a UWarriorGameInstance"));
		return false;
	}

	const TArray<FWarriorItemInstance> Taken = GameInstance->GetStash()->TakeItemsForRun(LoadoutItemIds);
	UHeroEquipmentComponent* Equipment = Hero->GetHeroEquipmentComponent();
	TArray<FWarriorItemInstance> Loose(Taken);
	// 양손 무기가 밀어낸 기본 방패는 창고에서 온 것이 아니라 Taken에 없다
	for (const FWarriorItemInstance& Item : Equipment->InitializeLoadout(Taken))
	{
		if (!Taken.ContainsByPredicate([&Item](const FWarriorItemInstance& Other) { return Other.InstanceId == Item.InstanceId; }))
		{
			Loose.Add(Item);
		}
	}
	// 거절된 것뿐 아니라 같은 부위끼리 겹쳐 밀려난 것도 창고에서 이미 빠졌으므로 가방으로 보낸다.
	const TArray<FWarriorItemInstance> Equipped = Equipment->GetEquippedItems();
	for (const FWarriorItemInstance& Item : Loose)
	{
		if (!Equipped.ContainsByPredicate([&Item](const FWarriorItemInstance& Worn) { return Worn.InstanceId == Item.InstanceId; })
			&& !Hero->GetHeroInventoryComponent()->AddToBag(Item))
		{
			AWarriorItemPickup::SpawnPickup(GetWorld(), Item, Hero->GetActorLocation());
		}
	}
	Hero->GetHeroInventoryComponent()->SetPotions(GameInstance->GetStash()->TakePotionsForRun(UHeroInventoryComponent::MaxPotionsPerType));

	Hero->GetWarriorAbilitySystemComponent()->RegisterGameplayTagEvent(WarriorGameplayTags::Shared_Status_Dead, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ThisClass::HandleHeroDeadTagChanged);
	// 맵 틈으로 떨어져 KillZ에서 Destroy되면 사망 태그 없이 사라진다
	Hero->OnDestroyed.AddUniqueDynamic(this, &ThisClass::HandleHeroDestroyed);

	LootStream.Initialize(FMath::Rand());
	for (TActorIterator<AWarriorDungeonEnemySpawner> It(GetWorld()); It; ++It)
	{
		It->OnEnemyKilled.AddUObject(this, &ThisClass::HandleEnemyKilled);
		It->SpawnEnemies();
	}
	for (TActorIterator<AWarriorTreasureChest> It(GetWorld()); It; ++It)
	{
		It->OnChestOpened.AddUObject(this, &ThisClass::HandleChestOpened);
	}
	for (TActorIterator<AWarriorExtractionZone> It(GetWorld()); It; ++It)
	{
		It->OnExtractionCompleted.AddUObject(this, &ThisClass::ExtractRun);
	}
	SetZonesActive(true);
	for (TActorIterator<AWarriorDarkness> It(GetWorld()); It; ++It)
	{
		It->Begin();
	}

	RunResultItems.Reset();
	SetRunState(EWarriorRunState::InProgress);
	return true;
}

void AWarriorDungeonGameMode::ExtractRun()
{
	if (RunState == EWarriorRunState::InProgress)
	{
		FinishRun(true);
	}
}

float AWarriorDungeonGameMode::GetDropChance(const UClass* EnemyClass) const
{
	for (const UClass* Class = EnemyClass; Class; Class = Class->GetSuperClass())
	{
		if (const float* Chance = LootSettings.DropChanceByEnemyClass.Find(TSoftClassPtr<AWarriorEnemyCharacter>(Class)))
		{
			return *Chance;
		}
	}
	return 0.f;
}

FWarriorRarityWeights AWarriorDungeonGameMode::GetRarityWeights(EWarriorDungeonZone Zone, EWarriorGameDifficulty Difficulty) const
{
	FWarriorRarityWeights Weights = LootSettings.RarityWeightsByZone.FindRef(Zone);
	const float* Scale = LootSettings.RareWeightScaleByDifficulty.Find(Difficulty);
	Weights.Rare *= Scale ? *Scale : 1.f;
	Weights.Epic *= Scale ? *Scale : 1.f;
	return Weights;
}

AWarriorHeroCharacter* AWarriorDungeonGameMode::FindHero() const
{
	// 싱글플레이라 주인공은 하나다.
	TActorIterator<AWarriorHeroCharacter> It(GetWorld());
	return It ? *It : nullptr;
}

void AWarriorDungeonGameMode::FinishRun(bool bExtracted)
{
	const AWarriorHeroCharacter* Hero = FindHero();
	const TArray<FWarriorItemInstance> Carried = Hero ? Hero->GetHeroInventoryComponent()->GetCarriedItems() : TArray<FWarriorItemInstance>();
	RunResultItems = Carried.FilterByPredicate([](const FWarriorItemInstance& Item) { return !UWarriorStash::IsStarterItem(Item); });

	RunResultPotions = Hero ? Hero->GetHeroInventoryComponent()->GetPotions() : TMap<EWarriorPotionType, int32>();

	if (UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>())
	{
		GameInstance->GetStash()->CompleteRun(bExtracted, Carried, RunResultPotions);
	}
	// 보스 막대가 결과 화면 위에 남지 않게 한다
	for (TActorIterator<AWarriorEnemyCharacter> It(GetWorld()); It; ++It)
	{
		It->GetEnemyUIComponent()->RemoveEnemyDrawnWidgetsIfAny();
	}
	SetZonesActive(false);
	for (TActorIterator<AWarriorDarkness> It(GetWorld()); It; ++It)
	{
		It->Stop();
	}
	SetRunState(bExtracted ? EWarriorRunState::Extracted : EWarriorRunState::Died);
}

void AWarriorDungeonGameMode::SetRunState(EWarriorRunState NewState)
{
	RunState = NewState;
	OnRunStateChanged.Broadcast(RunState);
}

void AWarriorDungeonGameMode::SetZonesActive(bool bActive) const
{
	for (TActorIterator<AWarriorExtractionZone> It(GetWorld()); It; ++It)
	{
		It->SetZoneActive(bActive);
	}
}

void AWarriorDungeonGameMode::HandleHeroDeadTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0 && RunState == EWarriorRunState::InProgress)
	{
		FinishRun(false);
	}
}

void AWarriorDungeonGameMode::HandleHeroDestroyed(AActor* DestroyedActor)
{
	if (RunState == EWarriorRunState::InProgress)
	{
		FinishRun(false);
	}
}

void AWarriorDungeonGameMode::HandleEnemyKilled(AActor* Enemy, EWarriorDungeonZone Zone, const FVector& Location)
{
	if (RunState == EWarriorRunState::InProgress && Enemy)
	{
		RollDropAt(GetDropChance(Enemy->GetClass()), Zone, Location);
	}
}

void AWarriorDungeonGameMode::HandleChestOpened(const AWarriorTreasureChest& Chest)
{
	for (int32 Index = 0; RunState == EWarriorRunState::InProgress && Index < Chest.ItemCount; ++Index)
	{
		RollDropAt(1.f, Chest.Zone, Chest.GetDropLocation(Index));
	}
}

void AWarriorDungeonGameMode::RollDropAt(float Chance, EWarriorDungeonZone Zone, const FVector& Location)
{
	const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>();
	const TConstArrayView<FWarriorAffixRangeRow> AffixRanges = GameInstance ? TConstArrayView<FWarriorAffixRangeRow>(GameInstance->GetAffixRanges()) : TConstArrayView<FWarriorAffixRangeRow>();

	const TOptional<FWarriorItemInstance> Drop = WarriorLoot::RollDrop(Chance, GetRarityWeights(Zone, CurrentGameDifficulty),
		LootSettings.ItemPool, AffixRanges, LootStream);
	if (Drop.IsSet())
	{
		AWarriorItemPickup::SpawnPickup(GetWorld(), Drop.GetValue(), Location);
	}
}
