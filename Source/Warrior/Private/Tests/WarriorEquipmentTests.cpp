#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"
#include "Tests/WarriorTestAbilities.h"
#include "AbilitySystem/GE_HeroEquipment.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemRolling.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"

namespace
{
	// Content/Items/Definitions의 테스트용 정의: 투구(Head, Warrior, MaxHealth 20, DefensePower 5), 로브(Chest, Mage, MaxHealth 10)
	const TCHAR* HelmName = TEXT("DA_Item_Helm_Test");
	const TCHAR* RobeName = TEXT("DA_Item_Robe_MageOnly");

	FWarriorItemInstance MakeCommonItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}

	FGameplayAttribute StatAttribute(const FGameplayTag& StatTag)
	{
		if (StatTag == WarriorGameplayTags::Stat_MaxHealth) return UWarriorAttributeSet::GetMaxHealthAttribute();
		if (StatTag == WarriorGameplayTags::Stat_AttackPower) return UWarriorAttributeSet::GetAttackPowerAttribute();
		if (StatTag == WarriorGameplayTags::Stat_DefensePower) return UWarriorAttributeSet::GetDefensePowerAttribute();
		if (StatTag == WarriorGameplayTags::Stat_MovementSpeed) return UWarriorAttributeSet::GetMovementSpeedAttribute();
		if (StatTag == WarriorGameplayTags::Stat_AttackSpeed) return UWarriorAttributeSet::GetAttackSpeedAttribute();
		return FGameplayAttribute();
	}

	struct FEquipmentTestRig : WarriorTests::FAbilityTestRig
	{
		UHeroEquipmentComponent* Equipment = nullptr;

		FEquipmentTestRig()
		{
			SetBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 100.f);
			SetBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 100.f);
			SetBase(UWarriorAttributeSet::GetAttackPowerAttribute(), 0.f);
			SetBase(UWarriorAttributeSet::GetDefensePowerAttribute(), 0.f);

			Equipment = NewObject<UHeroEquipmentComponent>(Pawn);
			Equipment->RegisterComponent();
			Equipment->SetClassTag(WarriorGameplayTags::Class_Warrior);
		}

		int32 EquipmentEffectCount() const { return ASC->GetGameplayEffectCount(UGE_HeroEquipment::StaticClass(), nullptr); }

		FWarriorItemInstance RollHelm(EWarriorItemRarity Rarity, int32 Seed) const
		{
			FRandomStream Stream(Seed);
			const UWarriorItemDefinition* Helm = UWarriorItemDefinition::LoadDefinition(MakeCommonItem(HelmName).DefinitionId);
			return Helm ? WarriorItemRolling::MakeItemInstance(*Helm, Rarity, GetDefault<UWarriorGameInstance>()->GetAffixRanges(), Stream) : FWarriorItemInstance();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentAddsBaseStatsTest, "DungeonCrawler.Equipment.EquipAddsBaseStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentAddsBaseStatsTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;

	TestTrue(TEXT("Equip common helm"), Rig.Equipment->Equip(MakeCommonItem(HelmName)));
	TestEqual(TEXT("MaxHealth"), Rig.Get(UWarriorAttributeSet::GetMaxHealthAttribute()), 120.f);
	TestEqual(TEXT("DefensePower"), Rig.Get(UWarriorAttributeSet::GetDefensePowerAttribute()), 5.f);
	TestEqual(TEXT("MovementSpeed untouched"), Rig.Get(UWarriorAttributeSet::GetMovementSpeedAttribute()), 1.f);
	TestEqual(TEXT("AttackSpeed untouched"), Rig.Get(UWarriorAttributeSet::GetAttackSpeedAttribute()), 1.f);
	TestNotNull(TEXT("Head slot holds the helm"), Rig.Equipment->FindEquippedItem(WarriorGameplayTags::Item_Slot_Head));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentAddsAffixesTest, "DungeonCrawler.Equipment.EquipAddsAffixes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentAddsAffixesTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;
	const FWarriorItemInstance Helm = Rig.RollHelm(EWarriorItemRarity::Epic, 7);
	if (!TestEqual(TEXT("Epic helm rolled three affixes from the game instance ranges"), Helm.Affixes.Num(), 3))
	{
		return true;
	}

	TMap<FGameplayAttribute, float> Expected = {
		{UWarriorAttributeSet::GetMaxHealthAttribute(), 120.f},
		{UWarriorAttributeSet::GetAttackPowerAttribute(), 0.f},
		{UWarriorAttributeSet::GetDefensePowerAttribute(), 5.f},
		{UWarriorAttributeSet::GetMovementSpeedAttribute(), 1.f},
		{UWarriorAttributeSet::GetAttackSpeedAttribute(), 1.f}
	};
	for (const FWarriorItemAffix& Affix : Helm.Affixes)
	{
		Expected.FindChecked(StatAttribute(Affix.StatTag)) += Affix.Value;
	}

	TestTrue(TEXT("Equip epic helm"), Rig.Equipment->Equip(Helm));
	for (const TPair<FGameplayAttribute, float>& Pair : Expected)
	{
		TestEqual(Pair.Key.GetName(), Rig.Get(Pair.Key), Pair.Value);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentNoResidueTest, "DungeonCrawler.Equipment.RepeatedEquipLeavesNoResidue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentNoResidueTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;

	for (int32 Seed = 0; Seed < 5; ++Seed)
	{
		TestTrue(FString::Printf(TEXT("Equip %d"), Seed), Rig.Equipment->Equip(Rig.RollHelm(EWarriorItemRarity::Epic, Seed)));
		TestTrue(FString::Printf(TEXT("Unequip %d"), Seed), Rig.Equipment->Unequip(WarriorGameplayTags::Item_Slot_Head));
	}

	TestEqual(TEXT("No equipment effect left"), Rig.EquipmentEffectCount(), 0);
	TestNull(TEXT("Head slot empty"), Rig.Equipment->FindEquippedItem(WarriorGameplayTags::Item_Slot_Head));
	TestEqual(TEXT("MaxHealth"), Rig.Get(UWarriorAttributeSet::GetMaxHealthAttribute()), 100.f);
	TestEqual(TEXT("AttackPower"), Rig.Get(UWarriorAttributeSet::GetAttackPowerAttribute()), 0.f);
	TestEqual(TEXT("DefensePower"), Rig.Get(UWarriorAttributeSet::GetDefensePowerAttribute()), 0.f);
	TestEqual(TEXT("MovementSpeed"), Rig.Get(UWarriorAttributeSet::GetMovementSpeedAttribute()), 1.f);
	TestEqual(TEXT("AttackSpeed"), Rig.Get(UWarriorAttributeSet::GetAttackSpeedAttribute()), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentSameSlotReplacesTest, "DungeonCrawler.Equipment.EquipSameSlotReplaces",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentSameSlotReplacesTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;

	TestTrue(TEXT("First helm"), Rig.Equipment->Equip(MakeCommonItem(HelmName)));
	TestTrue(TEXT("Second helm"), Rig.Equipment->Equip(MakeCommonItem(HelmName)));

	TestEqual(TEXT("One equipment effect"), Rig.EquipmentEffectCount(), 1);
	TestEqual(TEXT("MaxHealth counts one helm"), Rig.Get(UWarriorAttributeSet::GetMaxHealthAttribute()), 120.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentWrongClassTest, "DungeonCrawler.Equipment.WrongClassRejected",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentWrongClassTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

	TestFalse(TEXT("Warrior cannot wear the mage robe"), Rig.Equipment->Equip(MakeCommonItem(RobeName)));
	TestEqual(TEXT("No equipment effect"), Rig.EquipmentEffectCount(), 0);
	TestEqual(TEXT("MaxHealth unchanged"), Rig.Get(UWarriorAttributeSet::GetMaxHealthAttribute()), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentBusyTest, "DungeonCrawler.Equipment.BusyTagsRejectEquip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentBusyTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);

	const FGameplayTag BusyTags[] = {
		WarriorGameplayTags::Player_Status_Rolling,
		WarriorGameplayTags::Player_Status_Blocking
	};
	for (const FGameplayTag& BusyTag : BusyTags)
	{
		Rig.ASC->AddLooseGameplayTag(BusyTag);
		TestFalse(FString::Printf(TEXT("Rejected while %s"), *BusyTag.ToString()), Rig.Equipment->Equip(MakeCommonItem(HelmName)));
		Rig.ASC->RemoveLooseGameplayTag(BusyTag);
	}

	TestEqual(TEXT("No equipment effect"), Rig.EquipmentEffectCount(), 0);
	TestTrue(TEXT("Accepted once idle"), Rig.Equipment->Equip(MakeCommonItem(HelmName)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentLoadoutFillsHealthTest, "DungeonCrawler.Equipment.InitializeLoadoutFillsHealth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentLoadoutFillsHealthTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;
	Rig.SetBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 50.f);

	const FWarriorItemInstance Loadout[] = {MakeCommonItem(HelmName)};
	Rig.Equipment->InitializeLoadout(Loadout);

	TestEqual(TEXT("MaxHealth"), Rig.Get(UWarriorAttributeSet::GetMaxHealthAttribute()), 120.f);
	TestEqual(TEXT("CurrentHealth filled"), Rig.Get(UWarriorAttributeSet::GetCurrentHealthAttribute()), 120.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentUnequipLowersHealthTest, "DungeonCrawler.Equipment.UnequipLowersCurrentHealth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentUnequipLowersHealthTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;
	const FWarriorItemInstance Loadout[] = {MakeCommonItem(HelmName)};
	Rig.Equipment->InitializeLoadout(Loadout);

	TestTrue(TEXT("Unequip helm"), Rig.Equipment->Unequip(WarriorGameplayTags::Item_Slot_Head));
	TestEqual(TEXT("MaxHealth"), Rig.Get(UWarriorAttributeSet::GetMaxHealthAttribute()), 100.f);
	TestEqual(TEXT("CurrentHealth cut to the new max"), Rig.Get(UWarriorAttributeSet::GetCurrentHealthAttribute()), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentHitReactTest, "DungeonCrawler.Equipment.ActiveHitReactAbilityRejectsEquip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentHitReactTest::RunTest(const FString& Parameters)
{
	const FEquipmentTestRig Rig;
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FGameplayAbilitySpecHandle HitReact = Rig.ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestHitReactAbility::StaticClass()));
	if (!TestTrue(TEXT("Hit react ability active"), Rig.ASC->TryActivateAbility(HitReact)))
	{
		return true;
	}

	TestFalse(TEXT("Rejected while hit-reacting"), Rig.Equipment->Equip(MakeCommonItem(HelmName)));
	TestEqual(TEXT("No equipment effect"), Rig.EquipmentEffectCount(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
