// Fill out your copyright notice in the Description page of Project Settings.


#include "Controllers/WarriorHeroController.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemRolling.h"
#include "WarriorGameInstance.h"

AWarriorHeroController::AWarriorHeroController()
{
	HeroTeamID = FGenericTeamId(0);
}

FGenericTeamId AWarriorHeroController::GetGenericTeamId() const
{
	return HeroTeamID;
}
void AWarriorHeroController::DebugEquipItem(FName DefinitionName, int32 RarityIndex, int32 Seed)
{
	const AWarriorHeroCharacter* Hero = GetPawn<AWarriorHeroCharacter>();
	const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>();
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName));
	if (!Hero || !GameInstance || !Definition)
	{
		UE_LOG(LogTemp, Warning, TEXT("DebugEquipItem: no hero, game instance or definition for %s"), *DefinitionName.ToString());
		return;
	}

	const EWarriorItemRarity Rarity = static_cast<EWarriorItemRarity>(FMath::Clamp(RarityIndex, 0, static_cast<int32>(EWarriorItemRarity::Epic)));
	FRandomStream Stream(Seed);
	const FWarriorItemInstance Item = WarriorItemRolling::MakeItemInstance(*Definition, Rarity, GameInstance->GetAffixRanges(), Stream);

	UE_LOG(LogTemp, Display, TEXT("DebugEquipItem: %s %s, %d affixes"), *DefinitionName.ToString(), *UEnum::GetValueAsString(Rarity), Item.Affixes.Num());
	for (const FWarriorItemAffix& Affix : Item.Affixes)
	{
		UE_LOG(LogTemp, Display, TEXT("  %s +%.3f"), *Affix.StatTag.ToString(), Affix.Value);
	}
	const bool bEquipped = Hero->GetHeroEquipmentComponent()->Equip(Item);
	UE_LOG(LogTemp, Display, TEXT("DebugEquipItem: %s"), bEquipped ? TEXT("equipped") : TEXT("rejected"));
}

void AWarriorHeroController::DebugUnequipSlot(FName SlotTagName)
{
	const AWarriorHeroCharacter* Hero = GetPawn<AWarriorHeroCharacter>();
	const FGameplayTag SlotTag = FGameplayTag::RequestGameplayTag(SlotTagName, false);
	const bool bUnequipped = Hero && SlotTag.IsValid() && Hero->GetHeroEquipmentComponent()->Unequip(SlotTag);
	UE_LOG(LogTemp, Display, TEXT("DebugUnequipSlot %s: %s"), *SlotTagName.ToString(), bUnequipped ? TEXT("unequipped") : TEXT("nothing to unequip"));
}
