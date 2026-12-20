#include "Components/Inventory/HeroInventoryComponent.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/WarriorItemDefinition.h"

void UHeroInventoryComponent::AddToBag(const FWarriorItemInstance& Item)
{
	FWarriorItemInstance& Added = BagItems.Add_GetRef(Item);
	if (!Added.InstanceId.IsValid())
	{
		Added.InstanceId = FGuid::NewGuid();
	}
	OnInventoryChanged.Broadcast();
}

bool UHeroInventoryComponent::EquipItem(const FWarriorItemInstance& Item)
{
	TOptional<FWarriorItemInstance> Previous;
	if (!EquipAndTakePrevious(Item, Previous))
	{
		return false;
	}
	if (Previous.IsSet())
	{
		BagItems.Add(Previous.GetValue());
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UHeroInventoryComponent::EquipFromBag(const FGuid& ItemId)
{
	const FWarriorItemInstance* Found = BagItems.FindByPredicate([&ItemId](const FWarriorItemInstance& Item) { return Item.InstanceId == ItemId; });
	if (!Found)
	{
		return false;
	}

	TOptional<FWarriorItemInstance> Previous;
	if (!EquipAndTakePrevious(*Found, Previous))
	{
		return false;
	}
	FWarriorItemInstance Removed;
	RemoveFromBag(ItemId, Removed);
	if (Previous.IsSet())
	{
		BagItems.Add(Previous.GetValue());
	}
	OnInventoryChanged.Broadcast();
	return true;
}

bool UHeroInventoryComponent::UnequipToBag(FGameplayTag SlotTag)
{
	UHeroEquipmentComponent* Equipment = GetEquipment();
	const FWarriorItemInstance* Equipped = Equipment->FindEquippedItem(SlotTag);
	if (!Equipped)
	{
		return false;
	}

	const FWarriorItemInstance Item = *Equipped;
	if (!Equipment->Unequip(SlotTag))
	{
		return false;
	}
	BagItems.Add(Item);
	OnInventoryChanged.Broadcast();
	return true;
}

AWarriorItemPickup* UHeroInventoryComponent::DropFromBag(const FGuid& ItemId)
{
	const FWarriorItemInstance* Found = BagItems.FindByPredicate([&ItemId](const FWarriorItemInstance& Item) { return Item.InstanceId == ItemId; });
	if (!Found)
	{
		return nullptr;
	}

	const AWarriorHeroCharacter* Hero = GetOwningPawn<AWarriorHeroCharacter>();
	const float HalfHeight = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Location = Hero->GetActorLocation() + Hero->GetActorForwardVector() * 100.f - FVector(0.f, 0.f, HalfHeight - 20.f);

	AWarriorItemPickup* Pickup = AWarriorItemPickup::SpawnPickup(GetWorld(), *Found, Location);
	if (!Pickup)
	{
		return nullptr;
	}
	FWarriorItemInstance Removed;
	RemoveFromBag(ItemId, Removed);
	OnInventoryChanged.Broadcast();
	return Pickup;
}

bool UHeroInventoryComponent::EquipFromPickup(AWarriorItemPickup* Pickup)
{
	if (!IsValid(Pickup))
	{
		return false;
	}

	TOptional<FWarriorItemInstance> Previous;
	if (!EquipAndTakePrevious(Pickup->GetItem(), Previous))
	{
		return false;
	}
	if (Previous.IsSet())
	{
		BagItems.Add(Previous.GetValue());
	}
	UnregisterNearbyPickup(Pickup);
	Pickup->Destroy();
	OnInventoryChanged.Broadcast();
	return true;
}

bool UHeroInventoryComponent::TakePickupToBag(AWarriorItemPickup* Pickup)
{
	if (!IsValid(Pickup))
	{
		return false;
	}

	FWarriorItemInstance& Added = BagItems.Add_GetRef(Pickup->GetItem());
	if (!Added.InstanceId.IsValid())
	{
		Added.InstanceId = FGuid::NewGuid();
	}
	UnregisterNearbyPickup(Pickup);
	Pickup->Destroy();
	OnInventoryChanged.Broadcast();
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
	Carried.Append(BagItems);
	return Carried;
}

UHeroEquipmentComponent* UHeroInventoryComponent::GetEquipment() const
{
	return GetOwningPawn<AWarriorHeroCharacter>()->GetHeroEquipmentComponent();
}

bool UHeroInventoryComponent::EquipAndTakePrevious(const FWarriorItemInstance& Item, TOptional<FWarriorItemInstance>& OutPrevious) const
{
	UHeroEquipmentComponent* Equipment = GetEquipment();
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
	if (!Definition)
	{
		return false;
	}

	if (const FWarriorItemInstance* Equipped = Equipment->FindEquippedItem(Definition->SlotTag))
	{
		OutPrevious = *Equipped;
	}
	if (!Equipment->Equip(Item))
	{
		OutPrevious.Reset();
		return false;
	}
	return true;
}

bool UHeroInventoryComponent::RemoveFromBag(const FGuid& ItemId, FWarriorItemInstance& OutItem)
{
	const int32 Index = BagItems.IndexOfByPredicate([&ItemId](const FWarriorItemInstance& Item) { return Item.InstanceId == ItemId; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	OutItem = BagItems[Index];
	BagItems.RemoveAt(Index);
	return true;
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
