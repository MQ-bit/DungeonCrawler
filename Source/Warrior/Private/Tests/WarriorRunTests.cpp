#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"
#include "Tests/WarriorTestEnemy.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Dungeon/WarriorDungeonBuilder.h"
#include "Dungeon/WarriorDungeonEnemySpawner.h"
#include "Dungeon/WarriorExtractionZone.h"
#include "Dungeon/WarriorTreasureChest.h"
#include "GameModes/WarriorDungeonGameMode.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorStash.h"
#include "Kismet/GameplayStatics.h"
#include "WarriorGameInstance.h"

namespace
{
	const TCHAR* RunTestSlot = TEXT("DungeonCrawlerTestSlot");

	/** 실제 세이브 슬롯을 건드리지 않도록 테스트 슬롯을 앞뒤로 지운다. 리그보다 먼저 만들어지고 나중에 사라지게 첫 번째 부모로 둔다. */
	struct FRunTestSlotGuard
	{
		FRunTestSlotGuard() { UGameplayStatics::DeleteGameInSlot(RunTestSlot, 0); }
		~FRunTestSlotGuard() { UGameplayStatics::DeleteGameInSlot(RunTestSlot, 0); }
	};

	FWarriorItemInstance MakeRunItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}

	bool HasItem(TConstArrayView<FWarriorItemInstance> Items, const FGuid& Id)
	{
		return Items.ContainsByPredicate([&Id](const FWarriorItemInstance& Item) { return Item.InstanceId == Id; });
	}

	struct FRunTestRig : FRunTestSlotGuard, WarriorTests::FHeroTestRig
	{
		UWarriorGameInstance* GameInstance = nullptr;
		AWarriorDungeonGameMode* GameMode = nullptr;
		TArray<EWarriorRunState> States;

		FRunTestRig()
		{
			GameInstance = NewObject<UWarriorGameInstance>();
			World->SetGameInstance(GameInstance);
			GameInstance->GetStash()->LoadFromSlot(RunTestSlot);

			GameMode = World->SpawnActor<AWarriorDungeonGameMode>();
			GameMode->OnRunStateChanged.AddLambda([this](EWarriorRunState State) { States.Add(State); });
		}

		UHeroInventoryComponent* Inventory() const { return Hero->GetHeroInventoryComponent(); }

		/** 창고에 넣는 공개 경로는 탈출뿐이라 그 길로 채운다. */
		FWarriorItemInstance PutInStash(const TCHAR* DefinitionName) const
		{
			const FWarriorItemInstance Item = MakeRunItem(DefinitionName);
			GameInstance->GetStash()->CompleteRun(true, { Item });
			return Item;
		}

		TArray<FWarriorItemInstance> ReloadStashItems() const
		{
			UWarriorStash* Reloaded = NewObject<UWarriorStash>();
			Reloaded->LoadFromSlot(RunTestSlot);
			return Reloaded->GetItems();
		}

		FGuid EquippedId(const FGameplayTag& SlotTag) const
		{
			const FWarriorItemInstance* Item = Equipment()->FindEquippedItem(SlotTag);
			return Item ? Item->InstanceId : FGuid();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunWaitsForDungeonTest, "DungeonCrawler.Run.StartRunWaitsForDungeon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunWaitsForDungeonTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	TestTrue(TEXT("a hand-made map is always ready"), Rig.GameMode->IsDungeonReady());

	const FWarriorItemInstance Helm = Rig.PutInStash(TEXT("DA_Item_Helm_Test"));
	Rig.World->SpawnActor<AWarriorDungeonBuilder>();
	TestFalse(TEXT("an unfinished dungeon is not ready"), Rig.GameMode->IsDungeonReady());
	TestFalse(TEXT("start rejected"), Rig.GameMode->StartRun({ Helm.InstanceId }));
	TestTrue(TEXT("helm stays in the saved stash"), HasItem(Rig.ReloadStashItems(), Helm.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunStartRunTakesLoadoutTest, "DungeonCrawler.Run.StartRunTakesLoadout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunStartRunTakesLoadoutTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	const FWarriorItemInstance Helm = Rig.PutInStash(TEXT("DA_Item_Helm_Test"));

	TestTrue(TEXT("started"), Rig.GameMode->StartRun({ Helm.InstanceId }));
	TestEqual(TEXT("helm equipped"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Head), Helm.InstanceId);
	TestFalse(TEXT("helm left the saved stash"), HasItem(Rig.ReloadStashItems(), Helm.InstanceId));
	TestTrue(TEXT("in progress"), Rig.GameMode->GetRunState() == EWarriorRunState::InProgress);

	TestFalse(TEXT("second start rejected"), Rig.GameMode->StartRun({}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunStartRunRejectedGoesToBagTest, "DungeonCrawler.Run.StartRunRejectedGoesToBag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunStartRunRejectedGoesToBagTest::RunTest(const FString& Parameters)
{
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	FRunTestRig Rig;
	const FWarriorItemInstance Robe = Rig.PutInStash(TEXT("DA_Item_Robe_MageOnly"));

	TestTrue(TEXT("started"), Rig.GameMode->StartRun({ Robe.InstanceId }));
	TestTrue(TEXT("robe in bag"), HasItem(Rig.Inventory()->GetBagItems(), Robe.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunStartRunBothHandsKeepsStarterShieldTest, "DungeonCrawler.Run.StartRunBothHandsWeaponKeepsStarterShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunStartRunBothHandsKeepsStarterShieldTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	Rig.Hero->GetHeroEquipmentComponent()->Equip(MakeRunItem(TEXT("DA_Item_Shield_Starter")));
	const FGuid StarterId = Rig.EquippedId(WarriorGameplayTags::Item_Slot_Shield);
	const FWarriorItemInstance BothHands = Rig.PutInStash(TEXT("DA_Item_Weapon_Test_BothHands"));

	TestTrue(TEXT("started"), Rig.GameMode->StartRun({ BothHands.InstanceId }));
	TestEqual(TEXT("both-hands weapon worn"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Weapon), BothHands.InstanceId);
	TestFalse(TEXT("shield slot empty"), Rig.EquippedId(WarriorGameplayTags::Item_Slot_Shield).IsValid());
	TestTrue(TEXT("starter shield in bag"), HasItem(Rig.Inventory()->GetBagItems(), StarterId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunStartRunOverflowTest, "DungeonCrawler.Run.StartRunOverflowIsNotLost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunStartRunOverflowTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	constexpr int32 HelmsInFullBag = UHeroInventoryComponent::BagColumns * UHeroInventoryComponent::BagRows / 4;
	TArray<FGuid> Ids;
	for (int32 Index = 0; Index < HelmsInFullBag + 2; ++Index)
	{
		Ids.Add(Rig.PutInStash(TEXT("DA_Item_Helm_Test")).InstanceId);
	}

	Rig.GameMode->StartRun(Ids);

	TestEqual(TEXT("bag is full"), Rig.Inventory()->GetBagEntries().Num(), HelmsInFullBag);
	int32 OnFloor = 0;
	for (TActorIterator<AWarriorItemPickup> It(Rig.World); It; ++It)
	{
		++OnFloor;
	}
	TestEqual(TEXT("one worn, the rest on the floor"), OnFloor, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunExtractStoresCarriedTest, "DungeonCrawler.Run.ExtractStoresCarried",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunExtractStoresCarriedTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	const FWarriorItemInstance Helm = Rig.PutInStash(TEXT("DA_Item_Helm_Test"));
	Rig.GameMode->StartRun({ Helm.InstanceId });
	const FWarriorItemInstance Legs = MakeRunItem(TEXT("DA_Item_Legs_Test"));
	Rig.Inventory()->AddToBag(Legs);

	Rig.GameMode->ExtractRun();

	const TArray<FWarriorItemInstance> Saved = Rig.ReloadStashItems();
	TestTrue(TEXT("helm saved"), HasItem(Saved, Helm.InstanceId));
	TestTrue(TEXT("legs saved"), HasItem(Saved, Legs.InstanceId));
	TestTrue(TEXT("extracted"), Rig.GameMode->GetRunState() == EWarriorRunState::Extracted);
	TestTrue(TEXT("state order"), Rig.States == TArray<EWarriorRunState>({ EWarriorRunState::InProgress, EWarriorRunState::Extracted }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunResultSkipsStarterShieldTest, "DungeonCrawler.Run.RunResultSkipsStarterShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunResultSkipsStarterShieldTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	Rig.GameMode->StartRun({});
	const FWarriorItemInstance Starter = MakeRunItem(TEXT("DA_Item_Shield_Starter"));
	const FWarriorItemInstance Legs = MakeRunItem(TEXT("DA_Item_Legs_Test"));
	Rig.Inventory()->AddToBag(Starter);
	Rig.Inventory()->AddToBag(Legs);

	Rig.GameMode->ExtractRun();

	TestFalse(TEXT("starter shield not in result"), HasItem(Rig.GameMode->GetRunResultItems(), Starter.InstanceId));
	TestTrue(TEXT("legs in result"), HasItem(Rig.GameMode->GetRunResultItems(), Legs.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunDeathLosesCarriedTest, "DungeonCrawler.Run.DeathLosesCarried",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunDeathLosesCarriedTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	const FWarriorItemInstance Helm = Rig.PutInStash(TEXT("DA_Item_Helm_Test"));
	Rig.GameMode->StartRun({ Helm.InstanceId });

	Rig.Hero->GetWarriorAbilitySystemComponent()->AddLooseGameplayTag(WarriorGameplayTags::Shared_Status_Dead);

	TestTrue(TEXT("died"), Rig.GameMode->GetRunState() == EWarriorRunState::Died);
	TestFalse(TEXT("helm lost"), HasItem(Rig.ReloadStashItems(), Helm.InstanceId));
	TestTrue(TEXT("helm listed as lost"), HasItem(Rig.GameMode->GetRunResultItems(), Helm.InstanceId));

	Rig.GameMode->ExtractRun();
	TestTrue(TEXT("still died"), Rig.GameMode->GetRunState() == EWarriorRunState::Died);
	TestFalse(TEXT("extract after death stores nothing"), HasItem(Rig.ReloadStashItems(), Helm.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunHeroDestroyedEndsRunTest, "DungeonCrawler.Run.HeroDestroyedEndsRun",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunHeroDestroyedEndsRunTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	const FWarriorItemInstance Helm = Rig.PutInStash(TEXT("DA_Item_Helm_Test"));
	Rig.GameMode->StartRun({ Helm.InstanceId });

	// KillZ 아래로 떨어진 폰은 사망 태그 없이 Destroy된다
	Rig.Hero->Destroy();

	TestTrue(TEXT("died"), Rig.GameMode->GetRunState() == EWarriorRunState::Died);
	TestFalse(TEXT("helm lost"), HasItem(Rig.ReloadStashItems(), Helm.InstanceId));
	TestTrue(TEXT("helm listed as lost"), HasItem(Rig.GameMode->GetRunResultItems(), Helm.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunZoneCompletionExtractsTest, "DungeonCrawler.Run.ZoneCompletionExtracts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunZoneCompletionExtractsTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	AWarriorExtractionZone* Zone = Rig.World->SpawnActor<AWarriorExtractionZone>(Rig.Hero->GetActorLocation(), FRotator::ZeroRotator);
	Rig.GameMode->StartRun({});

	Zone->AdvanceHold(Zone->HoldSeconds + 0.1f);

	TestTrue(TEXT("extracted"), Rig.GameMode->GetRunState() == EWarriorRunState::Extracted);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunEnemyKillDropsLootTest, "DungeonCrawler.Run.EnemyKillDropsLoot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunEnemyKillDropsLootTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	FWarriorDungeonLootSettings& Loot = Rig.GameMode->LootSettings;
	Loot.ItemPool = { FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Helm_Test")) };
	Loot.DropChanceByEnemyClass = { { TSoftClassPtr<AWarriorEnemyCharacter>(AWarriorEnemyCharacter::StaticClass()), 1.f } };
	Loot.RarityWeightsByZone = { { EWarriorDungeonZone::Shallow, FWarriorRarityWeights() } };

	AWarriorDungeonEnemySpawner* Spawner = Rig.World->SpawnActor<AWarriorDungeonEnemySpawner>(FVector(1000.f, 0.f, 0.f), FRotator::ZeroRotator);
	FWarriorEnemyWaveSpawnerInfo& Info = Spawner->Enemies.AddDefaulted_GetRef();
	Info.SoftEnemyClassToSpawn = AWarriorTestEnemyCharacter::StaticClass();
	Info.MinPerSpawnCount = 1;
	Info.MaxPerSpawnCount = 1;

	Rig.GameMode->StartRun({});
	TActorIterator<AWarriorTestEnemyCharacter> EnemyIt(Rig.World);
	if (!TestTrue(TEXT("enemy spawned"), static_cast<bool>(EnemyIt)))
	{
		return false;
	}
	const FVector KilledAt = EnemyIt->GetActorLocation();
	EnemyIt->Destroy();

	TArray<AWarriorItemPickup*> Pickups;
	for (TActorIterator<AWarriorItemPickup> It(Rig.World); It; ++It)
	{
		Pickups.Add(*It);
	}
	if (TestEqual(TEXT("one drop"), Pickups.Num(), 1))
	{
		TestTrue(TEXT("helm test"), Pickups[0]->GetItem().DefinitionId == Loot.ItemPool[0]);
		TestTrue(TEXT("common"), Pickups[0]->GetItem().Rarity == EWarriorItemRarity::Common);
		TestTrue(TEXT("at the kill"), FVector::Dist(Pickups[0]->GetActorLocation(), KilledAt) < 1.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunChestGivesLootTest, "DungeonCrawler.Run.ChestGivesLootOfItsZone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunChestGivesLootTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	FWarriorDungeonLootSettings& Loot = Rig.GameMode->LootSettings;
	Loot.ItemPool = { FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Helm_Test")) };
	FWarriorRarityWeights EpicOnly;
	EpicOnly.Common = 0.f;
	EpicOnly.Epic = 1.f;
	Loot.RarityWeightsByZone = { { EWarriorDungeonZone::Shallow, FWarriorRarityWeights() }, { EWarriorDungeonZone::Deep, EpicOnly } };
	AWarriorTreasureChest* Chest = Rig.World->SpawnActor<AWarriorTreasureChest>(FVector(1000.f, 0.f, 0.f), FRotator::ZeroRotator);
	Chest->Zone = EWarriorDungeonZone::Deep;
	Chest->ItemCount = 2;

	Rig.GameMode->StartRun({});
	Chest->FinishOpening();

	int32 EpicCount = 0;
	int32 Count = 0;
	for (TActorIterator<AWarriorItemPickup> It(Rig.World); It; ++It)
	{
		++Count;
		EpicCount += It->GetItem().Rarity == EWarriorItemRarity::Epic ? 1 : 0;
	}
	TestEqual(TEXT("two items"), Count, 2);
	TestEqual(TEXT("both from the deep zone"), EpicCount, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunDifficultyLootTest, "DungeonCrawler.Run.HarderDifficultyGivesRarerLoot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunDifficultyLootTest::RunTest(const FString& Parameters)
{
	const AWarriorDungeonGameMode* GameMode = GetDefault<AWarriorDungeonGameMode>();
	for (const EWarriorDungeonZone Zone : { EWarriorDungeonZone::Shallow, EWarriorDungeonZone::Middle, EWarriorDungeonZone::Deep })
	{
		float Previous = 0.f;
		for (const EWarriorGameDifficulty Difficulty : { EWarriorGameDifficulty::Easy, EWarriorGameDifficulty::Normal, EWarriorGameDifficulty::Hard, EWarriorGameDifficulty::Challenge })
		{
			const FWarriorRarityWeights Weights = GameMode->GetRarityWeights(Zone, Difficulty);
			const float RareShare = (Weights.Rare + Weights.Epic) / (Weights.Common + Weights.Uncommon + Weights.Rare + Weights.Epic);
			TestTrue(FString::Printf(TEXT("zone %d, difficulty %d: rare share %.3f grows from %.3f"), static_cast<int32>(Zone), static_cast<int32>(Difficulty), RareShare, Previous), RareShare > Previous);
			Previous = RareShare;
		}
	}
	TestEqual(TEXT("epics stay out of the shallow zone"), GameMode->GetRarityWeights(EWarriorDungeonZone::Shallow, EWarriorGameDifficulty::Challenge).Epic, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunPlacedPickupRollsItemTest, "DungeonCrawler.Run.PlacedPickupRollsItem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunPlacedPickupRollsItemTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	AWarriorItemPickup* Pickup = Rig.World->SpawnActor<AWarriorItemPickup>();
	Pickup->PlacedDefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Helm_Test"));
	Pickup->PlacedRarity = EWarriorItemRarity::Rare;
	Pickup->DispatchBeginPlay();

	TestTrue(TEXT("instance made"), Pickup->GetItem().InstanceId.IsValid());
	TestTrue(TEXT("placed definition"), Pickup->GetItem().DefinitionId == Pickup->PlacedDefinitionId);
	TestTrue(TEXT("placed rarity"), Pickup->GetItem().Rarity == EWarriorItemRarity::Rare);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunPotionsRoundTripTest, "DungeonCrawler.Run.PotionsPackedAndReturned",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunPotionsRoundTripTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	UWarriorStash* Stash = Rig.GameInstance->GetStash();
	Stash->AddPotions({ { EWarriorPotionType::Health, 5 } });
	Rig.GameMode->StartRun({});
	TestEqual(TEXT("belt packed to 3"), Rig.Inventory()->GetPotionCount(EWarriorPotionType::Health), 3);
	const auto Reloaded = [] { UWarriorStash* S = NewObject<UWarriorStash>(); S->LoadFromSlot(RunTestSlot); return S; };
	TestEqual(TEXT("2 left in saved stash"), Reloaded()->GetPotionCount(EWarriorPotionType::Health), 2);

	Rig.Inventory()->RemovePotion(EWarriorPotionType::Health);
	Rig.GameMode->ExtractRun();
	TestEqual(TEXT("2 drunk-left potions returned"), Reloaded()->GetPotionCount(EWarriorPotionType::Health), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRunPotionsLostOnDeathTest, "DungeonCrawler.Run.PotionsLostOnDeath",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRunPotionsLostOnDeathTest::RunTest(const FString& Parameters)
{
	FRunTestRig Rig;
	Rig.GameInstance->GetStash()->AddPotions({ { EWarriorPotionType::Health, 5 } });
	Rig.GameMode->StartRun({});
	Rig.Hero->GetWarriorAbilitySystemComponent()->AddLooseGameplayTag(WarriorGameplayTags::Shared_Status_Dead);
	UWarriorStash* Reloaded = NewObject<UWarriorStash>();
	Reloaded->LoadFromSlot(RunTestSlot);
	TestEqual(TEXT("belt lost, stash keeps the rest"), Reloaded->GetPotionCount(EWarriorPotionType::Health), 2);
	return true;
}

#endif
