#include "Components/Inventory/HeroInventoryComponent.h"
#include "Algo/Accumulate.h"
#include "Algo/Transform.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"
#include "WarriorGameplayTags.h"

bool UHeroInventoryComponent::AddToBag(const FWarriorItemInstance& Item)
{
	TOptional<FWarriorBagEntry> Entry = FindPlace(Item);
	if (!Entry)
	{
		return false;
	}
	if (!Entry->Item.InstanceId.IsValid())
	{
		Entry->Item.InstanceId = FGuid::NewGuid();
	}
	BagEntries.Add(MoveTemp(*Entry));
	OnInventoryChanged.Broadcast();
	return true;
}

EWarriorBagResult UHeroInventoryComponent::EquipFromBag(const FGuid& ItemId)
{
	const int32 Index = FindBagIndex(ItemId);
	if (Index == INDEX_NONE)
	{
		return EWarriorBagResult::Rejected;
	}

	const FWarriorBagEntry Entry = BagEntries[Index];
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Entry.Item.DefinitionId);
	const FWarriorItemInstance* Worn = Definition ? GetEquipment()->FindEquippedItem(Definition->SlotTag) : nullptr;
	TOptional<FWarriorBagEntry> Previous;
	if (Worn)
	{
		Previous = FindPlace(*Worn, Entry.Cell, ItemId);
		if (!Previous)
		{
			return EWarriorBagResult::NoRoom;
		}
	}
	// 양손 무기는 방패 칸도 비우므로 방패가 갈 자리까지 있어야 입는다
	const FWarriorItemInstance* WornShield = Definition && Definition->bUsesBothHands ? GetEquipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield) : nullptr;
	TOptional<FWarriorBagEntry> Shield;
	if (WornShield)
	{
		// 이전 무기가 차지할 칸을 피해 찾는다
		if (Previous)
		{
			BagEntries.Add(*Previous);
		}
		Shield = FindPlace(*WornShield, {}, ItemId);
		if (Previous)
		{
			BagEntries.Pop();
		}
		if (!Shield)
		{
			return EWarriorBagResult::NoRoom;
		}
	}
	if (!GetEquipment()->Equip(Entry.Item))
	{
		return EWarriorBagResult::Rejected;
	}

	BagEntries.RemoveAt(Index);
	if (Previous)
	{
		BagEntries.Add(MoveTemp(*Previous));
	}
	if (Shield)
	{
		BagEntries.Add(MoveTemp(*Shield));
	}
	OnInventoryChanged.Broadcast();
	return EWarriorBagResult::Done;
}

EWarriorBagResult UHeroInventoryComponent::UnequipToBag(FGameplayTag SlotTag, TOptional<FIntPoint> PreferredCell)
{
	const FWarriorItemInstance* Worn = GetEquipment()->FindEquippedItem(SlotTag);
	if (!Worn)
	{
		return EWarriorBagResult::Rejected;
	}
	TOptional<FWarriorBagEntry> Entry = FindPlace(*Worn, PreferredCell);
	if (!Entry)
	{
		return EWarriorBagResult::NoRoom;
	}
	if (!GetEquipment()->Unequip(SlotTag))
	{
		return EWarriorBagResult::Rejected;
	}
	BagEntries.Add(MoveTemp(*Entry));
	OnInventoryChanged.Broadcast();
	return EWarriorBagResult::Done;
}

bool UHeroInventoryComponent::MoveInBag(const FGuid& ItemId, const FIntPoint& Cell)
{
	const int32 Index = FindBagIndex(ItemId);
	if (Index == INDEX_NONE || !CanPlaceInBag(Cell, BagEntries[Index].Size, ItemId))
	{
		return false;
	}
	BagEntries[Index].Cell = Cell;
	OnInventoryChanged.Broadcast();
	return true;
}

bool UHeroInventoryComponent::CanPlaceInBag(const FIntPoint& Cell, const FIntPoint& Size, const FGuid& IgnoreId) const
{
	if (Cell.X < 0 || Cell.Y < 0 || Cell.X + Size.X > BagColumns || Cell.Y + Size.Y > BagRows)
	{
		return false;
	}
	return !BagEntries.ContainsByPredicate([&](const FWarriorBagEntry& Entry)
	{
		return Entry.Item.InstanceId != IgnoreId
			&& Cell.X < Entry.Cell.X + Entry.Size.X && Entry.Cell.X < Cell.X + Size.X
			&& Cell.Y < Entry.Cell.Y + Entry.Size.Y && Entry.Cell.Y < Cell.Y + Size.Y;
	});
}

AWarriorItemPickup* UHeroInventoryComponent::DropFromBag(const FGuid& ItemId)
{
	const int32 Index = FindBagIndex(ItemId);
	if (Index == INDEX_NONE)
	{
		return nullptr;
	}

	const AWarriorHeroCharacter* Hero = GetOwningPawn<AWarriorHeroCharacter>();
	const float HalfHeight = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Location = Hero->GetActorLocation() + Hero->GetActorForwardVector() * 100.f - FVector(0.f, 0.f, HalfHeight - 20.f);

	AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(GetWorld(), BagEntries[Index].Item, Location);
	if (!Pickup)
	{
		return nullptr;
	}
	BagEntries.RemoveAt(Index);
	OnInventoryChanged.Broadcast();
	return Pickup;
}

bool UHeroInventoryComponent::EquipFromPickup(AWarriorItemPickup* Pickup)
{
	if (!IsValid(Pickup))
	{
		return false;
	}

	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Pickup->GetItem().DefinitionId);
	const FWarriorItemInstance* Worn = Definition ? GetEquipment()->FindEquippedItem(Definition->SlotTag) : nullptr;
	const TOptional<FWarriorItemInstance> Previous = Worn ? TOptional<FWarriorItemInstance>(*Worn) : TOptional<FWarriorItemInstance>();
	const FWarriorItemInstance* WornShield = Definition && Definition->bUsesBothHands ? GetEquipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield) : nullptr;
	const TOptional<FWarriorItemInstance> Shield = WornShield ? TOptional<FWarriorItemInstance>(*WornShield) : TOptional<FWarriorItemInstance>();
	// 바닥 아이템과 맞바꿀 수 있는 것은 하나뿐이라, 방패는 가방에 자리가 없으면 줍지 않는다
	if (Shield && !FindPlace(*Shield))
	{
		return false;
	}
	if (!GetEquipment()->Equip(Pickup->GetItem()))
	{
		return false;
	}

	if (Shield)
	{
		AddToBag(*Shield);
	}
	if (Previous && !AddToBag(*Previous))
	{
		Pickup->SetItem(*Previous);
	}
	else
	{
		UnregisterNearbyPickup(Pickup);
		Pickup->Destroy();
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UHeroInventoryComponent::TakePickupToBag(AWarriorItemPickup* Pickup)
{
	if (!IsValid(Pickup) || !AddToBag(Pickup->GetItem()))
	{
		return false;
	}
	UnregisterNearbyPickup(Pickup);
	Pickup->Destroy();
	return true;
}

void UHeroInventoryComponent::RegisterNearbyPickup(AWarriorItemPickup* Pickup)
{
	if (IsValid(Pickup))
	{
		NearbyPickups.AddUnique(Pickup);
	}
}

void UHeroInventoryComponent::UnregisterNearbyPickup(AWarriorItemPickup* Pickup)
{
	NearbyPickups.Remove(Pickup);
}

AWarriorItemPickup* UHeroInventoryComponent::FindNearestPickup() const
{
	const FVector Origin = GetOwner()->GetActorLocation();
	AWarriorItemPickup* Nearest = nullptr;
	double NearestDistanceSquared = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<AWarriorItemPickup>& Weak : NearbyPickups)
	{
		AWarriorItemPickup* Pickup = Weak.Get();
		if (!IsValid(Pickup))
		{
			continue;
		}
		const double DistanceSquared = FVector::DistSquared(Origin, Pickup->GetActorLocation());
		if (DistanceSquared < NearestDistanceSquared)
		{
			NearestDistanceSquared = DistanceSquared;
			Nearest = Pickup;
		}
	}
	return Nearest;
}

TArray<FWarriorItemInstance> UHeroInventoryComponent::GetCarriedItems() const
{
	TArray<FWarriorItemInstance> Carried = GetEquipment()->GetEquippedItems();
	Carried.Append(GetBagItems());
	return Carried;
}

float UHeroInventoryComponent::GetCarriedWeight() const
{
	// shortcut: 부를 때마다 더한다(HUD와 스태미나가 매 프레임). 든 물건이 수십 개를 넘으면 바뀔 때만 더하기
	float Total = 0.f;
	for (const FWarriorItemInstance& Item : GetCarriedItems())
	{
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
		Total += Definition ? Definition->Weight : 0.f;
	}
	return Total;
}

TArray<FWarriorItemInstance> UHeroInventoryComponent::GetBagItems() const
{
	TArray<FWarriorItemInstance> Items;
	Algo::Transform(BagEntries, Items, &FWarriorBagEntry::Item);
	return Items;
}

int32 UHeroInventoryComponent::GetUsedBagCells() const
{
	return Algo::TransformAccumulate(BagEntries, [](const FWarriorBagEntry& Entry) { return Entry.Size.X * Entry.Size.Y; }, 0);
}

UHeroEquipmentComponent* UHeroInventoryComponent::GetEquipment() const
{
	return GetOwningPawn<AWarriorHeroCharacter>()->GetHeroEquipmentComponent();
}

int32 UHeroInventoryComponent::FindBagIndex(const FGuid& ItemId) const
{
	return BagEntries.IndexOfByPredicate([&ItemId](const FWarriorBagEntry& Entry) { return Entry.Item.InstanceId == ItemId; });
}

TOptional<FWarriorBagEntry> UHeroInventoryComponent::FindPlace(const FWarriorItemInstance& Item, TOptional<FIntPoint> PreferredCell, const FGuid& IgnoreId) const
{
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
	FWarriorBagEntry Entry;
	Entry.Item = Item;
	Entry.Size = Definition ? Definition->BagSize : FIntPoint(1, 1);
	if (PreferredCell && CanPlaceInBag(*PreferredCell, Entry.Size, IgnoreId))
	{
		Entry.Cell = *PreferredCell;
		return Entry;
	}
	for (Entry.Cell.Y = 0; Entry.Cell.Y < BagRows; ++Entry.Cell.Y)
	{
		for (Entry.Cell.X = 0; Entry.Cell.X < BagColumns; ++Entry.Cell.X)
		{
			if (CanPlaceInBag(Entry.Cell, Entry.Size, IgnoreId))
			{
				return Entry;
			}
		}
	}
	return {};
}

bool UHeroInventoryComponent::AddPotion(EWarriorPotionType Type)
{
	int32& Count = Potions.FindOrAdd(Type);
	if (Count >= MaxPotionsPerType)
	{
		return false;
	}
	++Count;
	OnInventoryChanged.Broadcast();
	return true;
}

bool UHeroInventoryComponent::RemovePotion(EWarriorPotionType Type)
{
	int32* Count = Potions.Find(Type);
	if (!Count || *Count <= 0)
	{
		return false;
	}
	--*Count;
	OnInventoryChanged.Broadcast();
	return true;
}

void UHeroInventoryComponent::SetPotions(const TMap<EWarriorPotionType, int32>& InPotions)
{
	Potions.Reset();
	for (const TPair<EWarriorPotionType, int32>& Pair : InPotions)
	{
		Potions.Add(Pair.Key, FMath::Clamp(Pair.Value, 0, MaxPotionsPerType));
	}
	OnInventoryChanged.Broadcast();
}
