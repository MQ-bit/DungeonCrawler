#pragma once

#include "CoreMinimal.h"
#include "Components/PawnExtensionComponentBase.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemTypes.h"
#include "HeroEquipmentComponent.generated.h"

class AWarriorHeroWeapon;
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

	/** 실패하면 아무것도 바꾸지 않고 false. 같은 부위에 입은 장비는 새 장비로 바뀐다. 양손 무기는 방패 칸도 비운다(방패를 가방으로 옮기는 일은 가방 컴포넌트가 한다). 무기를 꺼내 든 채 바꾸면 새 무기를 이어서 꺼낸다. 방패 없이 쥐는 법이 따로 있는 무기는 방패를 끼고 벗을 때도 넣었다가 다시 꺼낸다. */
	bool Equip(const FWarriorItemInstance& Item);

	bool Unequip(FGameplayTag SlotTag);

	bool IsHoldingBothHandsWeapon() const;

	/** 방패나 양손 무기를 끼었으면 true. 거짓인 동안 주인공에게 Player.Status.NoGuard가 붙어 막기 능력이 켜지지 않는다. */
	bool CanGuard() const;

	/** 모두 입힌 뒤 현재 체력을 최대 체력으로 채운다. 입히지 못한 아이템을 돌려준다. */
	TArray<FWarriorItemInstance> InitializeLoadout(TConstArrayView<FWarriorItemInstance> Items);

	void SetClassTag(FGameplayTag InClassTag) { ClassTag = InClassTag; }
	const FWarriorItemInstance* FindEquippedItem(FGameplayTag SlotTag) const { return EquippedItems.Find(SlotTag); }

	TArray<FWarriorItemInstance> GetEquippedItems() const;

	/** 그 부위에 입은 아이템의 기본 능력치와 접사 합. 없으면 0 */
	float GetSlotStat(FGameplayTag SlotTag, FGameplayTag StatTag) const;

protected:
	virtual void BeginPlay() override;

private:
	/** 그 부위에 입은 아이템의 갑옷 부위를, 없으면 기본 부위를 주인공 부위 메시에 넣는다. */
	void ApplySlotAppearance(FGameplayTag SlotTag) const;
	const UWarriorItemDefinition* FindEquippableDefinition(const FWarriorItemInstance& Item) const;
	void ClearSlot(FGameplayTag SlotTag);

	void RefreshGuardTag() const;

	bool IsBusy() const;
	bool IsWeaponDrawn() const;
	/** 꺼낸 무기를 바로 넣는다. 넣지 못했으면 false */
	bool StowDrawnWeapon(UAbilitySystemComponent& ASC) const;
	AWarriorHeroWeapon* SpawnHolsteredWeapon(const UWarriorItemDefinition& Definition) const;
	void ReplaceCarriedWeapon(AWarriorHeroWeapon* NewWeapon) const;
	/** 지금 든 무기에 방패 없이 쥐는 법이 따로 있으면 그 무기, 아니면 nullptr */
	AWarriorHeroWeapon* FindShieldDependentWeapon() const;
	void RefreshWeaponGrip() const;
	UAbilitySystemComponent* GetOwnerAbilitySystemComponent() const;

	UPROPERTY(EditDefaultsOnly, Category = "Equipment")
	TSubclassOf<UGameplayEffect> EquipmentEffectClass;

	/** 그 부위를 벗었을 때 보일 부위. 주인공의 부위 메시 컴포넌트 순서대로 대응한다. */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance", meta = (Categories = "Item.Slot"))
	TMap<FGameplayTag, FWarriorArmorPartList> DefaultArmorParts;

	/** 장갑을 낀 채 몸통이 비었을 때 보일 부위. 기본 튜닉은 소매가 장갑보다 굵어서 장갑이 소매를 뚫는다. 비면 DefaultArmorParts를 쓴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	FWarriorArmorPartList DefaultChestPartsWithGloves;

	UPROPERTY()
	TMap<FGameplayTag, FWarriorItemInstance> EquippedItems;

	TMap<FGameplayTag, FActiveGameplayEffectHandle> EquippedEffectHandles;

	FGameplayTag ClassTag;
};
