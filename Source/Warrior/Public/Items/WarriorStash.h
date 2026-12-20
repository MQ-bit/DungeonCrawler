#pragma once

#include "CoreMinimal.h"
#include "Items/WarriorItemTypes.h"
#include "UObject/Object.h"
#include "WarriorStash.generated.h"

/** 판 사이에 남는 창고. 바꿀 때마다 세이브 슬롯에 바로 쓴다. */
UCLASS()
class WARRIOR_API UWarriorStash : public UObject
{
	GENERATED_BODY()

public:
	/** 세이브가 없으면 빈 창고와 골드 0으로 시작한다. */
	void LoadFromSlot(const FString& InSlotName);

	/** 기존 세이브를 불러와 창고와 골드만 바꿔 쓰므로 난이도가 남는다. */
	bool Save() const;

	const TArray<FWarriorItemInstance>& GetItems() const { return Items; }
	int32 GetGold() const { return Gold; }

	static bool IsStarterItem(const FWarriorItemInstance& Item);

	/** 찾은 아이템만 빼서 돌려주고 저장한다. 없는 ID는 건너뛴다. */
	TArray<FWarriorItemInstance> TakeItemsForRun(TConstArrayView<FGuid> ItemIds);

	/** 탈출이면 기본 장비와 무효 아이템을 뺀 나머지를 넣고 저장한다. 사망이면 바꿀 것이 없다. */
	void CompleteRun(bool bExtracted, TConstArrayView<FWarriorItemInstance> CarriedItems, const TMap<EWarriorPotionType, int32>& CarriedPotions = {});

	int32 GetPotionCount(EWarriorPotionType Type) const { return Potions.FindRef(Type); }
	/** 종류마다 MaxPerType까지 창고에서 빼고 저장한다. */
	TMap<EWarriorPotionType, int32> TakePotionsForRun(int32 MaxPerType);
	/** 더하고 저장한다. */
	void AddPotions(const TMap<EWarriorPotionType, int32>& InPotions);

	static int32 GetPotionPrice(EWarriorPotionType Type);
	/** 골드가 모자라면 false. 사면 저장한다. */
	bool BuyPotion(EWarriorPotionType Type);

	bool SellItem(const FGuid& ItemId);

	static int32 GetSellPrice(EWarriorItemRarity Rarity);

	/** 판마다 새로 주는 기본 장비(도끼, 방패). 창고와 탈출 결과에 들어가지 않는다. */
	static TConstArrayView<FPrimaryAssetId> GetStarterItemIds();

private:
	FString SlotName;

	UPROPERTY()
	TArray<FWarriorItemInstance> Items;

	int32 Gold = 0;

	TMap<EWarriorPotionType, int32> Potions;
};
