#include "Components/Equipment/HeroEquipmentComponent.h"
#include "AbilitySystem/GE_HeroEquipment.h"
#include "Algo/Find.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "Items/WarriorItemDefinition.h"
#include "WarriorGameplayTags.h"

namespace
{
	// shortcut: 이름만 Axe이고 종류와 무관하게 들고 다니는 무기 하나를 가리킨다(꺼내기·넣기 GA가 몽타주와 애님 레이어를 무기 데이터에서 읽는다). 무기를 두 자루 들게 되면 Player.Weapon.Primary로 바꾼다
	FGameplayTag GetPrimaryWeaponTag() { return WarriorGameplayTags::Player_Weapon_Axe; }
}

UHeroEquipmentComponent::UHeroEquipmentComponent()
{
	EquipmentEffectClass = UGE_HeroEquipment::StaticClass();
}

void UHeroEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	const FGameplayTag ArmorSlots[] = { WarriorGameplayTags::Item_Slot_Head, WarriorGameplayTags::Item_Slot_Chest, WarriorGameplayTags::Item_Slot_Hands, WarriorGameplayTags::Item_Slot_Legs };
	for (const FGameplayTag& SlotTag : ArmorSlots)
	{
		ApplySlotAppearance(SlotTag);
	}
}

void UHeroEquipmentComponent::ApplySlotAppearance(FGameplayTag SlotTag) const
{
	// 장비 테스트처럼 주인공이 아닌 폰에 붙으면 겉모습이 없다
	AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(GetOwner());
	if (!Hero)
	{
		return;
	}

	if (SlotTag == WarriorGameplayTags::Item_Slot_Shield)
	{
		const FWarriorItemInstance* Item = EquippedItems.Find(SlotTag);
		const UWarriorItemDefinition* Definition = Item ? UWarriorItemDefinition::LoadDefinition(Item->DefinitionId) : nullptr;
		// shortcut: 방패 메시를 동기 로드한다. 갈아 낄 때 끊김이 보이면 비동기 로드로 바꾼다
		Hero->GetShieldMesh()->SetStaticMesh(Definition ? Definition->ShieldMesh.LoadSynchronous() : nullptr);
		Hero->SetShieldItemTransform(Definition ? Definition->ShieldMeshTransform : FTransform::Identity);
		return;
	}

	const bool bChestWithGloves = SlotTag == WarriorGameplayTags::Item_Slot_Chest && EquippedItems.Contains(WarriorGameplayTags::Item_Slot_Hands);
	const TArray<FWarriorArmorPart>* Parts = nullptr;
	if (const FWarriorItemInstance* Item = EquippedItems.Find(SlotTag))
	{
		const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item->DefinitionId);
		if (Definition && !Definition->ArmorParts.IsEmpty())
		{
			Parts = bChestWithGloves && !Definition->ArmorPartsWithGloves.IsEmpty() ? &Definition->ArmorPartsWithGloves : &Definition->ArmorParts;
		}
	}
	if (!Parts && bChestWithGloves && !DefaultChestPartsWithGloves.Parts.IsEmpty())
	{
		Parts = &DefaultChestPartsWithGloves.Parts;
	}
	if (!Parts)
	{
		if (const FWarriorArmorPartList* Defaults = DefaultArmorParts.Find(SlotTag))
		{
			Parts = &Defaults->Parts;
		}
	}

	const TArray<USkeletalMeshComponent*> Components = Hero->GetArmorPartComponents(SlotTag);
	for (int32 Index = 0; Index < Components.Num(); ++Index)
	{
		USkeletalMeshComponent* Component = Components[Index];
		const FWarriorArmorPart* Part = Parts && Parts->IsValidIndex(Index) ? &(*Parts)[Index] : nullptr;
		// shortcut: 부위 메시와 재질을 동기 로드한다. 갈아입을 때 끊김이 보이면 비동기 로드로 바꾼다
		USkeletalMesh* Mesh = Part ? Part->Mesh.LoadSynchronous() : nullptr;
		UMaterialInterface* Material = Part ? Part->Material.LoadSynchronous() : nullptr;

		Component->SetSkeletalMeshAsset(Mesh);
		Component->EmptyOverrideMaterials();
		if (Material)
		{
			for (int32 MaterialIndex = 0; MaterialIndex < Component->GetNumMaterials(); ++MaterialIndex)
			{
				Component->SetMaterial(MaterialIndex, Material);
			}
		}
		Component->SetVisibility(Mesh != nullptr);
	}

	if (SlotTag == WarriorGameplayTags::Item_Slot_Hands)
	{
		ApplySlotAppearance(WarriorGameplayTags::Item_Slot_Chest);
	}
}

bool UHeroEquipmentComponent::CanEquip(const FWarriorItemInstance& Item) const
{
	return FindEquippableDefinition(Item) != nullptr;
}

bool UHeroEquipmentComponent::Equip(const FWarriorItemInstance& Item)
{
	UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent();
	const UWarriorItemDefinition* Definition = FindEquippableDefinition(Item);
	const bool bIsWeapon = Definition && Definition->SlotTag == WarriorGameplayTags::Item_Slot_Weapon;
	const bool bChangesGrip = Definition && Definition->SlotTag == WarriorGameplayTags::Item_Slot_Shield && !EquippedItems.Contains(Definition->SlotTag) && FindShieldDependentWeapon();
	const bool bSwapDrawnWeapon = (bIsWeapon || bChangesGrip) && IsWeaponDrawn();
	if (!ASC || !EquipmentEffectClass || !Definition || IsBusy() || (bSwapDrawnWeapon && !StowDrawnWeapon(*ASC)))
	{
		UE_LOG(LogTemp, Warning, TEXT("Equip rejected: %s (no ability system, unknown item, class or slot not allowed, hero busy, or drawn weapon could not be stowed)"),
			*Item.DefinitionId.ToString());
		return false;
	}

	AWarriorHeroWeapon* NewWeapon = bIsWeapon ? SpawnHolsteredWeapon(*Definition) : nullptr;
	if (bIsWeapon && !NewWeapon)
	{
		UE_LOG(LogTemp, Warning, TEXT("Equip rejected: %s could not spawn its weapon"), *Item.DefinitionId.ToString());
		return false;
	}

	const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(EquipmentEffectClass, 1.f, ASC->MakeEffectContext());
	FGameplayEffectSpec& Spec = *SpecHandle.Data;

	// SetByCaller 값이 하나라도 빠지면 GAS가 에러를 내므로, 효과가 묻는 태그를 모두 0으로 먼저 채운다.
	for (const FGameplayModifierInfo& Modifier : Spec.Def->Modifiers)
	{
		Spec.SetSetByCallerMagnitude(Modifier.ModifierMagnitude.GetSetByCallerFloat().DataTag, 0.f);
	}
	auto AddStat = [&Spec](const FGameplayTag& StatTag, float Value)
	{
		if (float* Total = Spec.SetByCallerTagMagnitudes.Find(StatTag))
		{
			*Total += Value;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Equipment effect has no modifier for %s"), *StatTag.ToString());
		}
	};
	for (const TPair<FGameplayTag, float>& Stat : Definition->BaseStats)
	{
		AddStat(Stat.Key, Stat.Value);
	}
	for (const FWarriorItemAffix& Affix : Item.Affixes)
	{
		AddStat(Affix.StatTag, Affix.Value);
	}

	// 새 장비를 먼저 입히고 옛 장비를 벗겨야, 최대 체력이 잠깐 내려가 현재 체력을 깎는 일이 없다.
	const FActiveGameplayEffectHandle NewHandle = ASC->ApplyGameplayEffectSpecToSelf(Spec);
	if (const FActiveGameplayEffectHandle* OldHandle = EquippedEffectHandles.Find(Definition->SlotTag))
	{
		ASC->RemoveActiveGameplayEffect(*OldHandle);
	}
	EquippedEffectHandles.Add(Definition->SlotTag, NewHandle);
	FWarriorItemInstance& Stored = EquippedItems.Add(Definition->SlotTag, Item);
	// 시작 장비처럼 데이터 에셋에서 온 아이템은 GUID가 비어 있다. 창고와 가방은 GUID로 찾는다.
	if (!Stored.InstanceId.IsValid())
	{
		Stored.InstanceId = FGuid::NewGuid();
	}

	if (NewWeapon)
	{
		ReplaceCarriedWeapon(NewWeapon);
	}
	ApplySlotAppearance(Definition->SlotTag);
	if (bIsWeapon && Definition->bUsesBothHands)
	{
		ClearSlot(WarriorGameplayTags::Item_Slot_Shield);
	}
	if (bIsWeapon || bChangesGrip)
	{
		RefreshWeaponGrip();
	}
	RefreshGuardTag();
	if (bSwapDrawnWeapon)
	{
		ASC->TryActivateAbilitiesByTag(WarriorGameplayTags::Player_Ability_Equip_Axe.GetTag().GetSingleTagContainer());
	}
	return true;
}

bool UHeroEquipmentComponent::Unequip(FGameplayTag SlotTag)
{
	// shortcut: 꺼내기·넣기 GA가 무기 없는 상태를 처리하지 못해 무기 슬롯은 비우지 않는다. 그 GA를 일반화할 때 허용
	if (SlotTag == WarriorGameplayTags::Item_Slot_Weapon)
	{
		UE_LOG(LogTemp, Warning, TEXT("Unequip rejected: the weapon slot cannot be emptied"));
		return false;
	}
	if (!EquippedItems.Contains(SlotTag))
	{
		return false;
	}
	// 막는 중에 방패를 벗으면 막기 자세만 남는다
	UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent();
	if (SlotTag == WarriorGameplayTags::Item_Slot_Shield && ASC && ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Blocking))
	{
		return false;
	}
	const bool bChangesGrip = SlotTag == WarriorGameplayTags::Item_Slot_Shield && FindShieldDependentWeapon();
	const bool bRedrawWeapon = bChangesGrip && IsWeaponDrawn();
	if (bChangesGrip && (!ASC || IsBusy() || (bRedrawWeapon && !StowDrawnWeapon(*ASC))))
	{
		return false;
	}
	ClearSlot(SlotTag);
	if (bChangesGrip)
	{
		RefreshWeaponGrip();
	}
	RefreshGuardTag();
	if (bRedrawWeapon)
	{
		ASC->TryActivateAbilitiesByTag(WarriorGameplayTags::Player_Ability_Equip_Axe.GetTag().GetSingleTagContainer());
	}
	return true;
}

void UHeroEquipmentComponent::ClearSlot(FGameplayTag SlotTag)
{
	FActiveGameplayEffectHandle Handle;
	if (!EquippedEffectHandles.RemoveAndCopyValue(SlotTag, Handle))
	{
		return;
	}
	EquippedItems.Remove(SlotTag);

	if (UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		ASC->RemoveActiveGameplayEffect(Handle);
	}
	ApplySlotAppearance(SlotTag);
}

bool UHeroEquipmentComponent::IsHoldingBothHandsWeapon() const
{
	const FWarriorItemInstance* Weapon = EquippedItems.Find(WarriorGameplayTags::Item_Slot_Weapon);
	const UWarriorItemDefinition* Definition = Weapon ? UWarriorItemDefinition::LoadDefinition(Weapon->DefinitionId) : nullptr;
	return Definition && Definition->bUsesBothHands;
}

bool UHeroEquipmentComponent::CanGuard() const
{
	return EquippedItems.Contains(WarriorGameplayTags::Item_Slot_Shield) || IsHoldingBothHandsWeapon();
}

void UHeroEquipmentComponent::RefreshGuardTag() const
{
	if (UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		ASC->SetLooseGameplayTagCount(WarriorGameplayTags::Player_Status_NoGuard, CanGuard() ? 0 : 1);
	}
}

float UHeroEquipmentComponent::GetSlotStat(FGameplayTag SlotTag, FGameplayTag StatTag) const
{
	const FWarriorItemInstance* Item = EquippedItems.Find(SlotTag);
	const UWarriorItemDefinition* Definition = Item ? FindEquippableDefinition(*Item) : nullptr;
	if (!Definition)
	{
		return 0.f;
	}
	float Total = Definition->BaseStats.FindRef(StatTag);
	for (const FWarriorItemAffix& Affix : Item->Affixes)
	{
		if (Affix.StatTag == StatTag)
		{
			Total += Affix.Value;
		}
	}
	return Total;
}

TArray<FWarriorItemInstance> UHeroEquipmentComponent::GetEquippedItems() const
{
	TArray<FWarriorItemInstance> Items;
	EquippedItems.GenerateValueArray(Items);
	return Items;
}

TArray<FWarriorItemInstance> UHeroEquipmentComponent::InitializeLoadout(TConstArrayView<FWarriorItemInstance> Items)
{
	TArray<FWarriorItemInstance> Rejected;
	for (const FWarriorItemInstance& Item : Items)
	{
		const FWarriorItemInstance* WornShield = EquippedItems.Find(WarriorGameplayTags::Item_Slot_Shield);
		const TOptional<FWarriorItemInstance> Shield = WornShield ? TOptional<FWarriorItemInstance>(*WornShield) : TOptional<FWarriorItemInstance>();
		if (!Equip(Item))
		{
			Rejected.Add(Item);
		}
		// 양손 무기가 밀어낸 방패가 조용히 사라지지 않게 돌려준다
		else if (Shield && !EquippedItems.Contains(WarriorGameplayTags::Item_Slot_Shield))
		{
			Rejected.Add(*Shield);
		}
	}

	if (UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(),
			ASC->GetNumericAttribute(UWarriorAttributeSet::GetMaxHealthAttribute()));
	}
	return Rejected;
}

const UWarriorItemDefinition* UHeroEquipmentComponent::FindEquippableDefinition(const FWarriorItemInstance& Item) const
{
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
	if (!Definition || !Definition->IsEquippableBy(ClassTag))
	{
		return nullptr;
	}

	const FGameplayTag Slots[] = {
		WarriorGameplayTags::Item_Slot_Weapon,
		WarriorGameplayTags::Item_Slot_Head,
		WarriorGameplayTags::Item_Slot_Chest,
		WarriorGameplayTags::Item_Slot_Hands,
		WarriorGameplayTags::Item_Slot_Legs,
		WarriorGameplayTags::Item_Slot_Shield
	};
	if (!Algo::Find(Slots, Definition->SlotTag))
	{
		return nullptr;
	}
	if (Definition->SlotTag == WarriorGameplayTags::Item_Slot_Shield && IsHoldingBothHandsWeapon())
	{
		return nullptr;
	}
	return Definition;
}

bool UHeroEquipmentComponent::IsBusy() const
{
	const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent();
	if (!ASC)
	{
		return false;
	}

	static const FGameplayTagContainer BusyStatusTags = FGameplayTagContainer::CreateFromArray(TArray<FGameplayTag>{
		WarriorGameplayTags::Player_Status_Rolling,
		WarriorGameplayTags::Player_Status_Blocking});
	if (ASC->HasAnyMatchingGameplayTags(BusyStatusTags))
	{
		return true;
	}

	// 피격 반응과 공격 능력은 상태 태그를 붙이지 않아서 켜진 능력의 AssetTags로 본다.
	static const FGameplayTagContainer BusyAbilityTags = []
	{
		FGameplayTagContainer Tags = UWarriorAbilitySystemComponent::GetAttackAbilityTags();
		Tags.AddTag(WarriorGameplayTags::Shared_Ability_HitReact);
		return Tags;
	}();
	// 꺼내기와 넣기 능력은 무기를 옮겨 붙인 뒤에도 남은 동작 동안 켜져 있다. 옮기기 전까지만 바쁘다
	const FGameplayTag MovingWeaponTag = IsWeaponDrawn() ? WarriorGameplayTags::Player_Ability_Unequip_Axe : WarriorGameplayTags::Player_Ability_Equip_Axe;
	return ASC->GetActivatableAbilities().ContainsByPredicate([MovingWeaponTag](const FGameplayAbilitySpec& Spec)
	{
		return Spec.IsActive() && Spec.Ability
			&& (Spec.Ability->GetAssetTags().HasAny(BusyAbilityTags) || Spec.Ability->GetAssetTags().HasTag(MovingWeaponTag));
	});
}

bool UHeroEquipmentComponent::IsWeaponDrawn() const
{
	const AWarriorHeroCharacter* Hero = GetOwner<AWarriorHeroCharacter>();
	return Hero && Hero->GetHeroCombatComponent()->CurrentEquippedWeaponTag.IsValid();
}

bool UHeroEquipmentComponent::StowDrawnWeapon(UAbilitySystemComponent& ASC) const
{
	const FGameplayTagContainer DrawTags(WarriorGameplayTags::Player_Ability_Equip_Axe);
	const FGameplayTagContainer StowTags(WarriorGameplayTags::Player_Ability_Unequip_Axe);

	// 꺼내기와 넣기는 켜져 있는 동안 서로를 막으므로 남은 동작을 끊고 잇는다
	ASC.CancelAbilities(&DrawTags);
	// 무기에 딸린 입력, 동작 레이어, 능력은 넣기 GA가 거둔다. 등에 거는 이벤트를 바로 보내 넣는 동작을 기다리지 않는다
	ASC.TryActivateAbilitiesByTag(StowTags);
	FGameplayEventData EventData;
	ASC.HandleGameplayEvent(WarriorGameplayTags::Player_Event_Unequip_Axe, &EventData);
	ASC.CancelAbilities(&StowTags);
	return !IsWeaponDrawn();
}

AWarriorHeroWeapon* UHeroEquipmentComponent::SpawnHolsteredWeapon(const UWarriorItemDefinition& Definition) const
{
	AWarriorHeroCharacter* Hero = GetOwner<AWarriorHeroCharacter>();
	// shortcut: 동기 로드, 무기를 바꾸는 일은 드물다. 드롭을 자주 줍게 되면 비동기로
	UClass* WeaponClass = Definition.WeaponClass.LoadSynchronous();
	if (!Hero || !WeaponClass)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Hero;
	SpawnParams.Instigator = Hero;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorHeroWeapon* Weapon = GetWorld()->SpawnActor<AWarriorHeroWeapon>(WeaponClass, SpawnParams);
	if (Weapon)
	{
		Weapon->AttachToHolster(Hero->GetMesh());
		Weapon->ItemBaseDamage = Definition.WeaponBaseDamage;
	}
	return Weapon;
}

void UHeroEquipmentComponent::ReplaceCarriedWeapon(AWarriorHeroWeapon* NewWeapon) const
{
	UHeroCombatComponent* Combat = GetOwner<AWarriorHeroCharacter>()->GetHeroCombatComponent();
	if (AWarriorWeaponBase* OldWeapon = Combat->GetCharacterCarriedWeaponByTag(GetPrimaryWeaponTag()))
	{
		Combat->UnregisterSpawnedWeapon(GetPrimaryWeaponTag());
		OldWeapon->Destroy();
	}
	Combat->RegisterSpawnedWeapon(GetPrimaryWeaponTag(), NewWeapon, false);
}

AWarriorHeroWeapon* UHeroEquipmentComponent::FindShieldDependentWeapon() const
{
	const AWarriorHeroCharacter* Hero = GetOwner<AWarriorHeroCharacter>();
	AWarriorHeroWeapon* Weapon = Hero ? Hero->GetHeroCombatComponent()->GetHeroCarriedWeaponByTag(GetPrimaryWeaponTag()) : nullptr;
	return Weapon && Weapon->HasUnshieldedGrip() ? Weapon : nullptr;
}

void UHeroEquipmentComponent::RefreshWeaponGrip() const
{
	if (AWarriorHeroWeapon* Weapon = FindShieldDependentWeapon())
	{
		Weapon->SelectGrip(EquippedItems.Contains(WarriorGameplayTags::Item_Slot_Shield));
		Weapon->AttachToHolster(GetOwner<AWarriorHeroCharacter>()->GetMesh());
	}
}

UAbilitySystemComponent* UHeroEquipmentComponent::GetOwnerAbilitySystemComponent() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}
