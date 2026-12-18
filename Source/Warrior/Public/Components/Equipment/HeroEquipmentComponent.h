#pragma once

#include "CoreMinimal.h"
#include "Components/PawnExtensionComponentBase.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"
#include "HeroEquipmentComponent.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;
class UWarriorItemDefinition;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class WARRIOR_API UHeroEquipmentComponent : public UPawnExtensionComponentBase
{
	GENERATED_BODY()

public:
	UHeroEquipmentComponent();

	/** 정의를 찾을 수 있고, 직업이 허용되고, 부위가 Item.Slot.* 중 하나면 true */
	bool CanEquip(const FWarriorItemInstance& Item) const;

	/** 실패하면 아무것도 바꾸지 않고 false. 같은 부위에 입은 장비는 새 장비로 바뀐다. */
	bool Equip(const FWarriorItemInstance& Item);

	bool Unequip(FGameplayTag SlotTag);

	/** 모두 입힌 뒤 현재 체력을 최대 체력으로 채운다. */
	void InitializeLoadout(TConstArrayView<FWarriorItemInstance> Items);

	void SetClassTag(FGameplayTag InClassTag) { ClassTag = InClassTag; }
	const TArray<FWarriorItemInstance>& GetDefaultLoadout() const { return DefaultLoadout; }
	const FWarriorItemInstance* FindEquippedItem(FGameplayTag SlotTag) const { return EquippedItems.Find(SlotTag); }

private:
	const UWarriorItemDefinition* FindEquippableDefinition(const FWarriorItemInstance& Item) const;
	bool IsBusy() const;
	UAbilitySystemComponent* GetOwnerAbilitySystemComponent() const;

	UPROPERTY(EditDefaultsOnly, Category = "Equipment")
	TSubclassOf<UGameplayEffect> EquipmentEffectClass;

	// shortcut: ② 출정 준비가 장비 목록을 넘기기 전까지 쓰는 시작 장비
	UPROPERTY(EditDefaultsOnly, Category = "Equipment")
	TArray<FWarriorItemInstance> DefaultLoadout;

	UPROPERTY()
	TMap<FGameplayTag, FWarriorItemInstance> EquippedItems;

	TMap<FGameplayTag, FActiveGameplayEffectHandle> EquippedEffectHandles;

	FGameplayTag ClassTag;
};
