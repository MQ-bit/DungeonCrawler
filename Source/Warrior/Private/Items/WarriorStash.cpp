#include "Items/WarriorStash.h"
#include "Items/WarriorItemDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "SaveGame/WarriorSaveGame.h"

TConstArrayView<FPrimaryAssetId> UWarriorStash::GetStarterItemIds()
{
	// 정적 상수로 두면 다른 파일의 ItemAssetType보다 먼저 초기화될 수 있어서(유니티 빌드 묶음에 따라) 처음 부를 때 만든다
	static const FPrimaryAssetId Ids[] = {
		FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Axe_Starter")),
		FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, TEXT("DA_Item_Shield_Starter")),
	};
	return Ids;
}

void UWarriorStash::LoadFromSlot(const FString& InSlotName)
{
	SlotName = InSlotName;
	const UWarriorSaveGame* Save = UWarriorSaveGame::LoadOrCreate(SlotName);
	Items = Save->StashItems;
	Gold = Save->Gold;
}

bool UWarriorStash::Save() const
{
	if (SlotName.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Stash has no save slot; call LoadFromSlot first"));
		return false;
	}
	UWarriorSaveGame* Save = UWarriorSaveGame::LoadOrCreate(SlotName);
	Save->StashItems = Items;
	Save->Gold = Gold;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
}

bool UWarriorStash::IsStarterItem(const FWarriorItemInstance& Item)
{
	return GetStarterItemIds().Contains(Item.DefinitionId);
}

TArray<FWarriorItemInstance> UWarriorStash::TakeItemsForRun(TConstArrayView<FGuid> ItemIds)
{
	TArray<FWarriorItemInstance> Taken;
	for (const FGuid& Id : ItemIds)
	{
		const int32 Index = Items.IndexOfByPredicate([&Id](const FWarriorItemInstance& Item) { return Item.InstanceId == Id; });
		if (Index != INDEX_NONE)
		{
			Taken.Add(Items[Index]);
			Items.RemoveAt(Index);
		}
	}
	Save();
	return Taken;
}

void UWarriorStash::CompleteRun(bool bExtracted, TConstArrayView<FWarriorItemInstance> CarriedItems)
{
	if (!bExtracted)
	{
		return;
	}
	for (const FWarriorItemInstance& Item : CarriedItems)
	{
		if (Item.IsValid() && !IsStarterItem(Item))
		{
			Items.Add(Item);
		}
	}
	Save();
}

bool UWarriorStash::SellItem(const FGuid& ItemId)
{
	const int32 Index = Items.IndexOfByPredicate([&ItemId](const FWarriorItemInstance& Item) { return Item.InstanceId == ItemId; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	Gold += GetSellPrice(Items[Index].Rarity);
	Items.RemoveAt(Index);
	Save();
	return true;
}

int32 UWarriorStash::GetSellPrice(EWarriorItemRarity Rarity)
{
	switch (Rarity)
	{
	case EWarriorItemRarity::Uncommon: return 25;
	case EWarriorItemRarity::Rare:     return 60;
	case EWarriorItemRarity::Epic:     return 150;
	default:                           return 10;
	}
}
