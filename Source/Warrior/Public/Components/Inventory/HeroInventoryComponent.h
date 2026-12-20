#pragma once

#include "CoreMinimal.h"
#include "Components/PawnExtensionComponentBase.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"
#include "HeroInventoryComponent.generated.h"

class AWarriorItemPickup;
class UHeroEquipmentComponent;

DECLARE_MULTICAST_DELEGATE(FOnHeroInventoryChanged);

/** 판 중에 주인공이 들고 있는 가방. 입고 벗는 일은 장비 컴포넌트에 맡기고 가방과 바닥 아이템 사이를 옮긴다. */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class WARRIOR_API UHeroInventoryComponent : public UPawnExtensionComponentBase
{
	GENERATED_BODY()

public:
	/** 가방이나 입은 장비를 이 컴포넌트로 바꿨을 때 한 번 알린다. */
	FOnHeroInventoryChanged OnInventoryChanged;

	void AddToBag(const FWarriorItemInstance& Item);

	/** 같은 부위에 입던 장비는 가방으로 보낸다. */
	bool EquipItem(const FWarriorItemInstance& Item);

	/** 입었을 때만 가방에서 뺀다. */
	bool EquipFromBag(const FGuid& ItemId);

	bool UnequipToBag(FGameplayTag SlotTag);

	/** 주인공 앞 발밑에 떨어뜨린다. 없는 ID면 nullptr. */
	AWarriorItemPickup* DropFromBag(const FGuid& ItemId);

	/** 입으면 바닥 아이템을 없앤다. */
	bool EquipFromPickup(AWarriorItemPickup* Pickup);

	bool TakePickupToBag(AWarriorItemPickup* Pickup);

	void RegisterNearbyPickup(AWarriorItemPickup* Pickup);
	void UnregisterNearbyPickup(AWarriorItemPickup* Pickup);

	/** 사라진 아이템은 건너뛴다. */
	AWarriorItemPickup* FindNearestPickup() const;

	const TArray<FWarriorItemInstance>& GetBagItems() const { return BagItems; }

	/** 입은 장비 다음에 가방 */
	TArray<FWarriorItemInstance> GetCarriedItems() const;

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
	bool EquipAndTakePrevious(const FWarriorItemInstance& Item, TOptional<FWarriorItemInstance>& OutPrevious) const;
	bool RemoveFromBag(const FGuid& ItemId, FWarriorItemInstance& OutItem);

	UPROPERTY()
	TArray<FWarriorItemInstance> BagItems;

	TMap<EWarriorPotionType, int32> Potions;

	TArray<TWeakObjectPtr<AWarriorItemPickup>> NearbyPickups;
};
