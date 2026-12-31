#pragma once

#include "CoreMinimal.h"
#include "Components/PawnExtensionComponentBase.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"
#include "HeroInventoryComponent.generated.h"

class AWarriorItemPickup;
class UHeroEquipmentComponent;

DECLARE_MULTICAST_DELEGATE(FOnHeroInventoryChanged);

/** 가방에 놓인 아이템과 차지한 칸. 왼쪽 위 칸이 (0, 0)이다. */
struct FWarriorBagEntry
{
	FWarriorItemInstance Item;
	FIntPoint Cell = FIntPoint::ZeroValue;
	FIntPoint Size = FIntPoint(1, 1);
};

enum class EWarriorBagResult : uint8
{
	Done,
	NoRoom,
	/** 장비 쪽에서 거절했거나 없는 아이템 */
	Rejected
};

/** 판 중에 주인공이 들고 있는 격자 가방. 입고 벗는 일은 장비 컴포넌트에 맡기고 가방과 바닥 아이템 사이를 옮긴다. */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class WARRIOR_API UHeroInventoryComponent : public UPawnExtensionComponentBase
{
	GENERATED_BODY()

public:
	/** 가방이나 입은 장비를 이 컴포넌트로 바꿨을 때 한 번 알린다. */
	FOnHeroInventoryChanged OnInventoryChanged;

	static constexpr int32 BagColumns = 8;
	static constexpr int32 BagRows = 6;

	/** 빈자리를 찾아 넣는다. 자리가 없으면 false */
	bool AddToBag(const FWarriorItemInstance& Item);

	/** 같은 부위에 입던 장비는 가방으로 보내고, 그 자리가 없으면 입지 않는다. */
	EWarriorBagResult EquipFromBag(const FGuid& ItemId);

	/** PreferredCell에 놓을 수 없으면 다른 빈자리에 넣는다. */
	EWarriorBagResult UnequipToBag(FGameplayTag SlotTag, TOptional<FIntPoint> PreferredCell = {});

	bool MoveInBag(const FGuid& ItemId, const FIntPoint& Cell);

	/** IgnoreId가 차지한 칸은 빈 것으로 본다. */
	bool CanPlaceInBag(const FIntPoint& Cell, const FIntPoint& Size, const FGuid& IgnoreId = FGuid()) const;

	/** 주인공 앞 발밑에 떨어뜨린다. 없는 ID면 nullptr. */
	AWarriorItemPickup* DropFromBag(const FGuid& ItemId);

	/** 입던 장비는 가방으로 보내고, 자리가 없으면 바닥 아이템과 맞바꾼다. */
	bool EquipFromPickup(AWarriorItemPickup* Pickup);

	/** 가방에 자리가 없으면 바닥에 두고 false */
	bool TakePickupToBag(AWarriorItemPickup* Pickup);

	void RegisterNearbyPickup(AWarriorItemPickup* Pickup);
	void UnregisterNearbyPickup(AWarriorItemPickup* Pickup);

	/** 사라진 아이템은 건너뛴다. */
	AWarriorItemPickup* FindNearestPickup() const;

	const TArray<FWarriorBagEntry>& GetBagEntries() const { return BagEntries; }
	TArray<FWarriorItemInstance> GetBagItems() const;
	int32 GetUsedBagCells() const;

	/** 입은 장비 다음에 가방 */
	TArray<FWarriorItemInstance> GetCarriedItems() const;
	float GetCarriedWeight() const;

	static constexpr int32 MaxPotionsPerType = 3;

	int32 GetPotionCount(EWarriorPotionType Type) const { return Potions.FindRef(Type); }
	/** 허리띠가 가득이면 false */
	bool AddPotion(EWarriorPotionType Type);
	bool RemovePotion(EWarriorPotionType Type);
	const TMap<EWarriorPotionType, int32>& GetPotions() const { return Potions; }
	/** 종류별 최대로 자른다. */
	void SetPotions(const TMap<EWarriorPotionType, int32>& InPotions);

private:
	UHeroEquipmentComponent* GetEquipment() const;
	int32 FindBagIndex(const FGuid& ItemId) const;

	/** PreferredCell을 먼저 보고, 안 되면 왼쪽 위부터 빈자리를 찾는다. */
	TOptional<FWarriorBagEntry> FindPlace(const FWarriorItemInstance& Item, TOptional<FIntPoint> PreferredCell = {}, const FGuid& IgnoreId = FGuid()) const;

	TArray<FWarriorBagEntry> BagEntries;

	TMap<EWarriorPotionType, int32> Potions;

	TArray<TWeakObjectPtr<AWarriorItemPickup>> NearbyPickups;
};
