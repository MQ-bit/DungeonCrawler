#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemTypes.h"
#include "Items/WarriorStash.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SaveGame/WarriorSaveGame.h"
#include "WarriorGameplayTags.h"

namespace
{
	const TCHAR* StashTestSlot = TEXT("DungeonCrawlerTestSlot");

	/** 실제 세이브 슬롯을 건드리지 않도록 테스트 슬롯을 앞뒤로 지운다. */
	struct FStashTestSlotGuard
	{
		FStashTestSlotGuard() { UGameplayStatics::DeleteGameInSlot(StashTestSlot, 0); }
		~FStashTestSlotGuard() { UGameplayStatics::DeleteGameInSlot(StashTestSlot, 0); }
	};

	FWarriorItemInstance MakeStashItem(FName DefinitionName, EWarriorItemRarity Rarity = EWarriorItemRarity::Common)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		Item.Rarity = Rarity;
		return Item;
	}

	UWarriorStash* LoadTestStash()
	{
		UWarriorStash* Stash = NewObject<UWarriorStash>();
		Stash->LoadFromSlot(StashTestSlot);
		return Stash;
	}

	/** 창고에 아이템을 넣는 공개 경로는 탈출뿐이라 테스트도 그 길로 채운다. */
	UWarriorStash* MakeSavedStash(TConstArrayView<FWarriorItemInstance> Items)
	{
		UWarriorStash* Stash = LoadTestStash();
		Stash->CompleteRun(true, Items);
		return Stash;
	}

	bool ContainsItem(const UWarriorStash* Stash, const FGuid& Id)
	{
		return Stash->GetItems().ContainsByPredicate([&Id](const FWarriorItemInstance& Item) { return Item.InstanceId == Id; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashSaveLoadRoundTripTest, "DungeonCrawler.Stash.SaveLoadRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashSaveLoadRoundTripTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;

	FWarriorItemInstance Helm = MakeStashItem(TEXT("DA_Item_Helm_Test"), EWarriorItemRarity::Rare);
	FWarriorItemAffix& First = Helm.Affixes.AddDefaulted_GetRef();
	First.StatTag = WarriorGameplayTags::Stat_AttackPower;
	First.Value = 3.f;
	FWarriorItemAffix& Second = Helm.Affixes.AddDefaulted_GetRef();
	Second.StatTag = WarriorGameplayTags::Stat_MovementSpeed;
	Second.Value = 0.04f;
	const FWarriorItemInstance Legs = MakeStashItem(TEXT("DA_Item_Legs_Test"));

	UWarriorStash* Stash = MakeSavedStash({ Helm, Legs });
	// 골드를 더하는 공개 경로는 팔기뿐이다. 희귀(60)를 팔고 남은 골드를 비교한다.
	const FWarriorItemInstance Sold = MakeStashItem(TEXT("DA_Item_Legs_Test"), EWarriorItemRarity::Rare);
	Stash->CompleteRun(true, { Sold });
	TestTrue(TEXT("sell succeeds"), Stash->SellItem(Sold.InstanceId));

	const UWarriorStash* Loaded = LoadTestStash();
	if (!TestEqual(TEXT("two items after reload"), Loaded->GetItems().Num(), 2))
	{
		return false;
	}
	const FWarriorItemInstance* LoadedHelm = Loaded->GetItems().FindByPredicate(
		[&Helm](const FWarriorItemInstance& Item) { return Item.InstanceId == Helm.InstanceId; });
	if (!TestNotNull(TEXT("helm found by guid"), LoadedHelm))
	{
		return false;
	}
	TestEqual(TEXT("definition"), LoadedHelm->DefinitionId, Helm.DefinitionId);
	TestEqual(TEXT("rarity"), LoadedHelm->Rarity, EWarriorItemRarity::Rare);
	if (TestEqual(TEXT("affix count"), LoadedHelm->Affixes.Num(), 2))
	{
		TestTrue(TEXT("affix stat"), LoadedHelm->Affixes[1].StatTag == WarriorGameplayTags::Stat_MovementSpeed);
		TestEqual(TEXT("affix value"), LoadedHelm->Affixes[1].Value, 0.04f);
	}
	TestTrue(TEXT("legs found"), ContainsItem(Loaded, Legs.InstanceId));
	TestEqual(TEXT("gold"), Loaded->GetGold(), UWarriorSaveGame::StartingGold + 60);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashUnreadableSaveIsBackedUpTest, "DungeonCrawler.Stash.UnreadableSaveIsBackedUp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashUnreadableSaveIsBackedUpTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;
	const FString SaveDir = FPaths::ProjectSavedDir() / TEXT("SaveGames");
	const FString BackupPattern = SaveDir / FString(StashTestSlot) + TEXT(".corrupt-*.sav");
	const auto DeleteBackups = [&SaveDir, &BackupPattern]()
	{
		TArray<FString> Found;
		IFileManager::Get().FindFiles(Found, *BackupPattern, true, false);
		for (const FString& Name : Found)
		{
			IFileManager::Get().Delete(*(SaveDir / Name));
		}
	};
	DeleteBackups();

	const FString Garbage = TEXT("not a save game");
	TestTrue(TEXT("unreadable slot written"), FFileHelper::SaveStringToFile(Garbage, *(SaveDir / FString(StashTestSlot) + TEXT(".sav"))));
	AddExpectedMessage(TEXT("could not be read"), EAutomationExpectedErrorFlags::Contains, 1);

	UWarriorSaveGame::LoadOrCreate(StashTestSlot);

	TArray<FString> Backups;
	IFileManager::Get().FindFiles(Backups, *BackupPattern, true, false);
	if (TestEqual(TEXT("one copy kept"), Backups.Num(), 1))
	{
		FString Copied;
		FFileHelper::LoadFileToString(Copied, *(SaveDir / Backups[0]));
		TestEqual(TEXT("copy holds the unreadable bytes"), Copied, Garbage);
	}
	DeleteBackups();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashMissingSaveStartsEmptyTest, "DungeonCrawler.Stash.MissingSaveStartsEmpty",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashMissingSaveStartsEmptyTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;

	const UWarriorStash* Stash = LoadTestStash();
	TestEqual(TEXT("no items"), Stash->GetItems().Num(), 0);
	TestEqual(TEXT("starting gold"), Stash->GetGold(), UWarriorSaveGame::StartingGold);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashTakeItemsForRunTest, "DungeonCrawler.Stash.TakeItemsForRunRemovesAndSaves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashTakeItemsForRunTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;

	const FWarriorItemInstance Helm = MakeStashItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance Legs = MakeStashItem(TEXT("DA_Item_Legs_Test"));
	const FWarriorItemInstance Weapon = MakeStashItem(TEXT("DA_Item_Weapon_Test"));
	UWarriorStash* Stash = MakeSavedStash({ Helm, Legs, Weapon });

	const TArray<FWarriorItemInstance> Taken = Stash->TakeItemsForRun({ Helm.InstanceId, Weapon.InstanceId, FGuid::NewGuid() });

	TestEqual(TEXT("two taken"), Taken.Num(), 2);
	TestEqual(TEXT("one left"), Stash->GetItems().Num(), 1);
	TestTrue(TEXT("legs left"), ContainsItem(Stash, Legs.InstanceId));

	const UWarriorStash* Loaded = LoadTestStash();
	TestEqual(TEXT("one left after reload"), Loaded->GetItems().Num(), 1);
	TestTrue(TEXT("legs left after reload"), ContainsItem(Loaded, Legs.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashCompleteRunSkipsStarterTest, "DungeonCrawler.Stash.CompleteRunExtractedSkipsStarter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashCompleteRunSkipsStarterTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;

	const FWarriorItemInstance Starter = MakeStashItem(TEXT("DA_Item_Axe_Starter"));
	const FWarriorItemInstance Helm = MakeStashItem(TEXT("DA_Item_Helm_Test"));
	TestTrue(TEXT("starter recognised"), UWarriorStash::IsStarterItem(Starter));

	UWarriorStash* Stash = LoadTestStash();
	Stash->CompleteRun(true, { Starter, Helm });

	const UWarriorStash* Loaded = LoadTestStash();
	TestEqual(TEXT("only helm stored"), Loaded->GetItems().Num(), 1);
	TestTrue(TEXT("helm stored"), ContainsItem(Loaded, Helm.InstanceId));

	const FWarriorItemInstance Legs = MakeStashItem(TEXT("DA_Item_Legs_Test"));
	Stash->CompleteRun(false, { Legs });
	TestEqual(TEXT("death stores nothing"), LoadTestStash()->GetItems().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashCompleteRunSkipsStarterShieldTest, "DungeonCrawler.Stash.CompleteRunSkipsStarterShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashCompleteRunSkipsStarterShieldTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;

	const FWarriorItemInstance Starter = MakeStashItem(TEXT("DA_Item_Shield_Starter"));
	const FWarriorItemInstance Helm = MakeStashItem(TEXT("DA_Item_Helm_Test"));
	TestTrue(TEXT("starter shield recognised"), UWarriorStash::IsStarterItem(Starter));

	LoadTestStash()->CompleteRun(true, { Starter, Helm });

	const UWarriorStash* Loaded = LoadTestStash();
	TestEqual(TEXT("only helm stored"), Loaded->GetItems().Num(), 1);
	TestTrue(TEXT("helm stored"), ContainsItem(Loaded, Helm.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashSellItemAddsGoldTest, "DungeonCrawler.Stash.SellItemAddsGold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashSellItemAddsGoldTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;

	const FWarriorItemInstance Rare = MakeStashItem(TEXT("DA_Item_Helm_Test"), EWarriorItemRarity::Rare);
	UWarriorStash* Stash = MakeSavedStash({ Rare });

	TestTrue(TEXT("sold"), Stash->SellItem(Rare.InstanceId));
	TestEqual(TEXT("gold +60"), Stash->GetGold(), UWarriorSaveGame::StartingGold + 60);
	TestEqual(TEXT("item removed"), Stash->GetItems().Num(), 0);

	TestFalse(TEXT("unknown id"), Stash->SellItem(FGuid::NewGuid()));
	TestEqual(TEXT("gold unchanged"), Stash->GetGold(), UWarriorSaveGame::StartingGold + 60);

	const UWarriorStash* Loaded = LoadTestStash();
	TestEqual(TEXT("gold saved"), Loaded->GetGold(), UWarriorSaveGame::StartingGold + 60);
	TestEqual(TEXT("removal saved"), Loaded->GetItems().Num(), 0);

	TestEqual(TEXT("common price"), UWarriorStash::GetSellPrice(EWarriorItemRarity::Common), 10);
	TestEqual(TEXT("uncommon price"), UWarriorStash::GetSellPrice(EWarriorItemRarity::Uncommon), 25);
	TestEqual(TEXT("epic price"), UWarriorStash::GetSellPrice(EWarriorItemRarity::Epic), 150);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashDifficultySavePreservesStashTest, "DungeonCrawler.Stash.DifficultySavePreservesStash",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashDifficultySavePreservesStashTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;

	const FWarriorItemInstance Helm = MakeStashItem(TEXT("DA_Item_Helm_Test"));
	MakeSavedStash({ Helm });

	TestTrue(TEXT("difficulty saved"), UWarriorSaveGame::SaveDifficultyToSlot(EWarriorGameDifficulty::Hard, StashTestSlot));

	TestTrue(TEXT("stash kept"), ContainsItem(LoadTestStash(), Helm.InstanceId));
	const UWarriorSaveGame* Save = UWarriorSaveGame::LoadOrCreate(StashTestSlot);
	TestEqual(TEXT("difficulty"), Save->SavedCurrentGameDifficulty, EWarriorGameDifficulty::Hard);
	TestFalse(TEXT("a save starts with the control hints unseen"), Save->bControlHintsSeen);

	TestTrue(TEXT("control hints saved"), UWarriorSaveGame::SaveControlHintsSeenToSlot(StashTestSlot));
	LoadTestStash()->Save();
	TestTrue(TEXT("saving the stash keeps the hints seen"), UWarriorSaveGame::LoadOrCreate(StashTestSlot)->bControlHintsSeen);
	TestTrue(TEXT("saving the hints keeps the stash"), ContainsItem(LoadTestStash(), Helm.InstanceId));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashBuyPotionTest, "DungeonCrawler.Stash.BuyPotionSpendsGold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashBuyPotionTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;
	UWarriorStash* Stash = LoadTestStash();
	TestEqual(TEXT("health price"), UWarriorStash::GetPotionPrice(EWarriorPotionType::Health), 30);
	TestEqual(TEXT("mana price"), UWarriorStash::GetPotionPrice(EWarriorPotionType::Mana), 40);

	TestTrue(TEXT("buys health"), Stash->BuyPotion(EWarriorPotionType::Health));
	TestEqual(TEXT("gold -30"), Stash->GetGold(), 70);
	TestEqual(TEXT("one health"), Stash->GetPotionCount(EWarriorPotionType::Health), 1);
	const UWarriorStash* Loaded = LoadTestStash();
	TestEqual(TEXT("saved gold"), Loaded->GetGold(), 70);
	TestEqual(TEXT("saved potion"), Loaded->GetPotionCount(EWarriorPotionType::Health), 1);

	Stash->BuyPotion(EWarriorPotionType::Health);
	Stash->BuyPotion(EWarriorPotionType::Health);
	TestEqual(TEXT("10 gold left"), Stash->GetGold(), 10);
	TestFalse(TEXT("cannot afford mana"), Stash->BuyPotion(EWarriorPotionType::Mana));
	TestEqual(TEXT("gold unchanged"), Stash->GetGold(), 10);
	TestEqual(TEXT("no mana"), Stash->GetPotionCount(EWarriorPotionType::Mana), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorStashSavedZeroGoldTest, "DungeonCrawler.Stash.SavedZeroGoldStaysZero",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorStashSavedZeroGoldTest::RunTest(const FString& Parameters)
{
	FStashTestSlotGuard Guard;
	UWarriorSaveGame* Save = UWarriorSaveGame::LoadOrCreate(StashTestSlot);
	TestEqual(TEXT("new save starts with gold"), Save->Gold, UWarriorSaveGame::StartingGold);
	Save->Gold = 0;
	UGameplayStatics::SaveGameToSlot(Save, StashTestSlot, 0);
	TestEqual(TEXT("saved 0 is kept"), LoadTestStash()->GetGold(), 0);
	return true;
}

#endif
