#include "Components/Equipment/HeroEquipmentComponent.h"
#include "AbilitySystem/GE_HeroEquipment.h"
#include "Algo/Find.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Items/WarriorItemDefinition.h"
#include "WarriorGameplayTags.h"

UHeroEquipmentComponent::UHeroEquipmentComponent()
{
	EquipmentEffectClass = UGE_HeroEquipment::StaticClass();
}

bool UHeroEquipmentComponent::CanEquip(const FWarriorItemInstance& Item) const
{
	return FindEquippableDefinition(Item) != nullptr;
}

bool UHeroEquipmentComponent::Equip(const FWarriorItemInstance& Item)
{
	UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent();
	const UWarriorItemDefinition* Definition = FindEquippableDefinition(Item);
	if (!ASC || !EquipmentEffectClass || !Definition || IsBusy())
	{
		UE_LOG(LogTemp, Warning, TEXT("Equip rejected: %s (no ability system, unknown item, class or slot not allowed, or hero busy)"),
			*Item.DefinitionId.ToString());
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
	EquippedItems.Add(Definition->SlotTag, Item);
	return true;
}

bool UHeroEquipmentComponent::Unequip(FGameplayTag SlotTag)
{
	FActiveGameplayEffectHandle Handle;
	if (!EquippedEffectHandles.RemoveAndCopyValue(SlotTag, Handle))
	{
		return false;
	}
	EquippedItems.Remove(SlotTag);

	if (UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		ASC->RemoveActiveGameplayEffect(Handle);
	}
	return true;
}

void UHeroEquipmentComponent::InitializeLoadout(TConstArrayView<FWarriorItemInstance> Items)
{
	for (const FWarriorItemInstance& Item : Items)
	{
		Equip(Item);
	}

	if (UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent())
	{
		ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(),
			ASC->GetNumericAttribute(UWarriorAttributeSet::GetMaxHealthAttribute()));
	}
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
		WarriorGameplayTags::Item_Slot_Legs
	};
	return Algo::Find(Slots, Definition->SlotTag) ? Definition : nullptr;
}

bool UHeroEquipmentComponent::IsBusy() const
{
	const UAbilitySystemComponent* ASC = GetOwnerAbilitySystemComponent();
	if (!ASC)
	{
		return false;
	}

	FGameplayTagContainer BusyTags;
	BusyTags.AddTag(WarriorGameplayTags::Player_Status_Rolling);
	BusyTags.AddTag(WarriorGameplayTags::Player_Status_Blocking);
	BusyTags.AddTag(WarriorGameplayTags::Shared_Status_HitReact);
	if (ASC->HasAnyMatchingGameplayTags(BusyTags))
	{
		return true;
	}

	TArray<FGameplayAbilitySpec*> AttackSpecs;
	ASC->GetActivatableGameplayAbilitySpecsByAllMatchingTags(FGameplayTagContainer(WarriorGameplayTags::Player_Ability_Attack), AttackSpecs, false);
	return AttackSpecs.ContainsByPredicate([](const FGameplayAbilitySpec* Spec) { return Spec->IsActive(); });
}

UAbilitySystemComponent* UHeroEquipmentComponent::GetOwnerAbilitySystemComponent() const
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
}
