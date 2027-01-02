#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"
#include "Tests/WarriorTestAbilities.h"
#include "AbilitySystem/GE_HeroEquipment.h"
#include "AnimNotifies/WarriorAnimNotifies.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Animation/AnimMontage.h"
#include "Items/WarriorEquipLoad.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemRolling.h"
#include "WarriorGameInstance.h"
#include "WarriorGameplayTags.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Engine/LatentActionManager.h"
#include "TimerManager.h"
#include "DataAssets/Input/DataAsset_InputConfig.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ScopeExit.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"

namespace
{
	// Content/DungeonCrawler/Items/Definitions의 테스트용 정의: 투구(Head, Warrior, MaxHealth 20, DefensePower 5), 로브(Chest, Mage, MaxHealth 10)
	const TCHAR* HelmName = TEXT("DA_Item_Helm_Test");
	const TCHAR* RobeName = TEXT("DA_Item_Robe_MageOnly");
	// 테스트 투구, 장갑, 다리의 ArmorParts가 가리키는 엔진 메시. 서드파티 메시 없이도 돈다.
	const TCHAR* ArmorTestMeshPath = TEXT("/Engine/EngineMeshes/SkeletalCube.SkeletalCube");
	// 테스트 방패(DA_Item_Shield_Test)의 ShieldMesh가 가리키는 엔진 메시
	const TCHAR* ShieldTestMeshPath = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentArmorPartsFollowEquipTest, "DungeonCrawler.Equipment.ArmorPartsFollowEquip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentArmorPartsFollowEquipTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	const TArray<USkeletalMeshComponent*> HeadParts = Rig.Hero->GetArmorPartComponents(WarriorGameplayTags::Item_Slot_Head);
	if (!TestEqual(TEXT("one head part"), HeadParts.Num(), 1))
	{
		return false;
	}

	TestTrue(TEXT("helm equipped"), Rig.Equipment()->Equip(MakeCommonItem(HelmName)));
	TestTrue(TEXT("helm mesh shown"), HeadParts[0]->GetSkeletalMeshAsset() == LoadObject<USkeletalMesh>(nullptr, ArmorTestMeshPath));
	TestTrue(TEXT("helm part visible"), HeadParts[0]->IsVisible());

	TestTrue(TEXT("helm unequipped"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Head));
	TestNull(TEXT("back to the default, none in a bare hero"), HeadParts[0]->GetSkeletalMeshAsset());
	TestFalse(TEXT("empty part hidden"), HeadParts[0]->IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentArmorPartsClearUnusedTest, "DungeonCrawler.Equipment.ArmorPartsClearUnusedSlotParts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentArmorPartsClearUnusedTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	const TArray<USkeletalMeshComponent*> LegParts = Rig.Hero->GetArmorPartComponents(WarriorGameplayTags::Item_Slot_Legs);
	if (!TestEqual(TEXT("two leg parts"), LegParts.Num(), 2))
	{
		return false;
	}

	// 다리 테스트 아이템은 부위가 하나뿐이다
	TestTrue(TEXT("legs equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Legs_Test"))));
	TestTrue(TEXT("first part gets the mesh"), LegParts[0]->GetSkeletalMeshAsset() == LoadObject<USkeletalMesh>(nullptr, ArmorTestMeshPath));
	TestNull(TEXT("second part has no mesh"), LegParts[1]->GetSkeletalMeshAsset());
	TestFalse(TEXT("second part hidden"), LegParts[1]->IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentHandsSeparateFromChestTest, "DungeonCrawler.Equipment.HandsSeparateFromChest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentHandsSeparateFromChestTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	const TArray<USkeletalMeshComponent*> ChestParts = Rig.Hero->GetArmorPartComponents(WarriorGameplayTags::Item_Slot_Chest);
	const TArray<USkeletalMeshComponent*> HandParts = Rig.Hero->GetArmorPartComponents(WarriorGameplayTags::Item_Slot_Hands);
	if (!TestEqual(TEXT("one chest part"), ChestParts.Num(), 1) || !TestEqual(TEXT("one hand part"), HandParts.Num(), 1))
	{
		return false;
	}
	USkeletalMesh* TestMesh = LoadObject<USkeletalMesh>(nullptr, ArmorTestMeshPath);

	TestTrue(TEXT("gloves equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Hands_Test"))));
	TestTrue(TEXT("gloves shown"), HandParts[0]->GetSkeletalMeshAsset() == TestMesh);
	TestNull(TEXT("chest untouched"), ChestParts[0]->GetSkeletalMeshAsset());

	TestTrue(TEXT("chest equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Chest_Padded"))));
	TestTrue(TEXT("chest unequipped"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Chest));
	TestNotNull(TEXT("gloves still worn"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Hands));
	TestTrue(TEXT("gloves still shown"), HandParts[0]->GetSkeletalMeshAsset() == TestMesh);

	TestTrue(TEXT("gloves unequipped"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Hands));
	TestNull(TEXT("back to the default, none in a bare hero"), HandParts[0]->GetSkeletalMeshAsset());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentGlovesSwapEmptyChestTest, "DungeonCrawler.Equipment.GlovesSwapEmptyChest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentGlovesSwapEmptyChestTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	USkeletalMesh* GlovedMesh = LoadObject<USkeletalMesh>(nullptr, ArmorTestMeshPath);
	FStructProperty* GlovedProperty = FindFProperty<FStructProperty>(UHeroEquipmentComponent::StaticClass(), TEXT("DefaultChestPartsWithGloves"));
	if (!TestNotNull(TEXT("gloved chest property"), GlovedProperty))
	{
		return false;
	}
	GlovedProperty->ContainerPtrToValuePtr<FWarriorArmorPartList>(Rig.Equipment())->Parts.AddDefaulted_GetRef().Mesh = GlovedMesh;
	const USkeletalMeshComponent* Chest = Rig.Hero->GetArmorPartComponents(WarriorGameplayTags::Item_Slot_Chest)[0];

	TestTrue(TEXT("gloves equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Hands_Test"))));
	TestTrue(TEXT("empty chest swaps for gloves"), Chest->GetSkeletalMeshAsset() == GlovedMesh);

	TestTrue(TEXT("chest equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Chest_Padded"))));
	TestFalse(TEXT("worn chest wins over the gloved default"), Chest->GetSkeletalMeshAsset() == GlovedMesh);
	TestTrue(TEXT("chest unequipped"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Chest));
	TestTrue(TEXT("gloved default again"), Chest->GetSkeletalMeshAsset() == GlovedMesh);

	TestTrue(TEXT("gloves unequipped"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Hands));
	TestNull(TEXT("plain default without gloves"), Chest->GetSkeletalMeshAsset());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentGlovesSwapWornChestTest, "DungeonCrawler.Equipment.GlovesSwapWornChest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentGlovesSwapWornChestTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	const FWarriorItemInstance ChestItem = MakeCommonItem(TEXT("DA_Item_Chest_Plate"));
	UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(ChestItem.DefinitionId);
	if (!TestNotNull(TEXT("chest definition"), Definition))
	{
		return false;
	}
	USkeletalMesh* GlovedMesh = LoadObject<USkeletalMesh>(nullptr, ArmorTestMeshPath);
	const TArray<FWarriorArmorPart> SavedParts = Definition->ArmorPartsWithGloves;
	ON_SCOPE_EXIT
	{
		Definition->ArmorPartsWithGloves = SavedParts;
	};
	Definition->ArmorPartsWithGloves.Reset();
	Definition->ArmorPartsWithGloves.AddDefaulted_GetRef().Mesh = GlovedMesh;
	const USkeletalMeshComponent* Chest = Rig.Hero->GetArmorPartComponents(WarriorGameplayTags::Item_Slot_Chest)[0];

	TestTrue(TEXT("chest equipped"), Rig.Equipment()->Equip(ChestItem));
	TestFalse(TEXT("plain chest without gloves"), Chest->GetSkeletalMeshAsset() == GlovedMesh);
	TestTrue(TEXT("gloves equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Hands_Test"))));
	TestTrue(TEXT("worn chest swaps for gloves"), Chest->GetSkeletalMeshAsset() == GlovedMesh);

	TestTrue(TEXT("gloves unequipped"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Hands));
	TestFalse(TEXT("plain chest again"), Chest->GetSkeletalMeshAsset() == GlovedMesh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentHitFlashTest, "DungeonCrawler.Equipment.HitReactFlashesArmorParts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentHitFlashTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	UMaterialInterface* Flash = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));
	FObjectProperty* FlashProperty = FindFProperty<FObjectProperty>(AWarriorHeroCharacter::StaticClass(), TEXT("HitFlashOverlayMaterial"));
	if (!TestNotNull(TEXT("flash material property"), FlashProperty) || !TestNotNull(TEXT("engine material"), Flash))
	{
		return false;
	}
	FlashProperty->SetObjectPropertyValue_InContainer(Rig.Hero, Flash);

	TArray<USkeletalMeshComponent*> Parts;
	for (const FGameplayTag& SlotTag : { FGameplayTag(WarriorGameplayTags::Item_Slot_Head), FGameplayTag(WarriorGameplayTags::Item_Slot_Chest),
		FGameplayTag(WarriorGameplayTags::Item_Slot_Hands), FGameplayTag(WarriorGameplayTags::Item_Slot_Legs) })
	{
		Parts.Append(Rig.Hero->GetArmorPartComponents(SlotTag));
	}

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Rig.Hero, WarriorGameplayTags::Shared_Event_HitReact, FGameplayEventData());
	for (const USkeletalMeshComponent* Part : Parts)
	{
		TestTrue(FString::Printf(TEXT("%s flashes on hit"), *Part->GetName()), Part->GetOverlayMaterial() == Flash);
	}

	// 첫 진행 전에 건 타이머는 대기 상태라 첫 Tick은 활성화만 하고, 같은 프레임의 두 번째 Tick은 건너뛴다
	FTimerManager& Timers = Rig.World->GetTimerManager();
	Timers.Tick(0.f);
	++GFrameCounter;
	Timers.Tick(1.f);
	for (const USkeletalMeshComponent* Part : Parts)
	{
		TestNull(FString::Printf(TEXT("%s flash cleared"), *Part->GetName()), Part->GetOverlayMaterial());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentShieldWithoutBlockingTest, "DungeonCrawler.Equipment.ShieldShownWithoutBlocking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentShieldWithoutBlockingTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	UStaticMeshComponent* Shield = Rig.Hero->GetShieldMesh();
	if (!TestNotNull(TEXT("shield component"), Shield))
	{
		return false;
	}
	TestTrue(TEXT("shield equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Shield_Test"))));
	TestTrue(TEXT("shown without blocking"), Shield->IsVisible());

	UWarriorAbilitySystemComponent* ASC = Rig.Hero->GetWarriorAbilitySystemComponent();
	ASC->AddLooseGameplayTag(WarriorGameplayTags::Player_Status_Blocking);
	ASC->RemoveLooseGameplayTag(WarriorGameplayTags::Player_Status_Blocking);
	TestTrue(TEXT("still shown after blocking"), Shield->IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentShieldItemMeshTest, "DungeonCrawler.Equipment.ShieldItemSetsShieldMesh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentShieldItemMeshTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	UStaticMeshComponent* Shield = Rig.Hero->GetShieldMesh();
	TestNull(TEXT("no shield mesh before equipping"), Shield->GetStaticMesh().Get());

	TestTrue(TEXT("shield equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Shield_Test"))));
	UStaticMesh* Expected = LoadObject<UStaticMesh>(nullptr, ShieldTestMeshPath);
	TestNotNull(TEXT("test mesh loads"), Expected);
	TestTrue(TEXT("item shield mesh shown"), Shield->GetStaticMesh() == Expected);
	// 테스트 방패의 ShieldMeshTransform은 크기 2배다
	TestEqual(TEXT("item shield transform applied"), Shield->GetRelativeScale3D(), FVector(2.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentStarterShieldTest, "DungeonCrawler.Equipment.ShieldCanBeUnequipped",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentStarterShieldTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	UAbilitySystemComponent* ASC = Rig.Hero->GetAbilitySystemComponent();
	TestTrue(TEXT("starter shield equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Shield_Starter"))));
	TestNotNull(TEXT("starter has a mesh"), Rig.Hero->GetShieldMesh()->GetStaticMesh().Get());

	ASC->AddLooseGameplayTag(WarriorGameplayTags::Player_Status_Blocking);
	TestFalse(TEXT("not while blocking"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Shield));
	ASC->RemoveLooseGameplayTag(WarriorGameplayTags::Player_Status_Blocking);

	TestTrue(TEXT("unequipped"), Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Shield));
	TestNull(TEXT("slot empty"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield));
	TestNull(TEXT("mesh cleared"), Rig.Hero->GetShieldMesh()->GetStaticMesh().Get());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentBothHandsRejectsShieldTest, "DungeonCrawler.Equipment.BothHandsWeaponRejectsShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentBothHandsRejectsShieldTest::RunTest(const FString& Parameters)
{
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	WarriorTests::FHeroTestRig Rig;
	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Shield_Test")));
	TestTrue(TEXT("both-hands weapon equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Weapon_Test_BothHands"))));
	TestNull(TEXT("shield slot emptied"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield));

	TestFalse(TEXT("shield rejected"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Shield_Test"))));
	TestNull(TEXT("shield slot still empty"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentNoGuardTagTest, "DungeonCrawler.Equipment.NoGuardTagFollowsLoadout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentNoGuardTagTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	const UAbilitySystemComponent* ASC = Rig.Hero->GetAbilitySystemComponent();
	const auto HasNoGuard = [ASC]() { return ASC->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_NoGuard); };

	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Weapon_Test")));
	TestTrue(TEXT("one-hand weapon alone cannot guard"), HasNoGuard());
	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Shield_Test")));
	TestFalse(TEXT("shield guards"), HasNoGuard());
	Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Shield);
	TestTrue(TEXT("shield off"), HasNoGuard());
	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Weapon_Test_BothHands")));
	TestFalse(TEXT("both-hands weapon guards"), HasNoGuard());
	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Weapon_Test")));
	TestTrue(TEXT("back to one hand, shield stays in the bag"), HasNoGuard());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentLoadoutBothHandsTest, "DungeonCrawler.Equipment.LoadoutWithBothHandsWeaponReturnsShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentLoadoutBothHandsTest::RunTest(const FString& Parameters)
{
	// 방패가 뒤에 오는 순서에서만 거절 경고가 난다
	AddExpectedMessage(TEXT("Equip rejected"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	const FWarriorItemInstance Shield = MakeCommonItem(TEXT("DA_Item_Shield_Test"));
	const FWarriorItemInstance Weapon = MakeCommonItem(TEXT("DA_Item_Weapon_Test_BothHands"));
	for (const TArray<FWarriorItemInstance>& Order : { TArray<FWarriorItemInstance>{ Shield, Weapon }, TArray<FWarriorItemInstance>{ Weapon, Shield } })
	{
		WarriorTests::FHeroTestRig Rig;
		const TArray<FWarriorItemInstance> Returned = Rig.Equipment()->InitializeLoadout(Order);
		TestEqual(TEXT("only the shield comes back"), Returned.Num(), 1);
		TestTrue(TEXT("shield returned"), Returned.Num() == 1 && Returned[0].InstanceId == Shield.InstanceId);
		TestNull(TEXT("shield slot empty"), Rig.Equipment()->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipmentShieldOnBackTest, "DungeonCrawler.Equipment.ShieldOnBackUntilWeaponDrawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipmentShieldOnBackTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	UStaticMeshComponent* Shield = Rig.Hero->GetShieldMesh();
	TestTrue(TEXT("shield equipped"), Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Shield_Test"))));
	const FTransform Item = UWarriorItemDefinition::LoadDefinition(MakeCommonItem(TEXT("DA_Item_Shield_Test")).DefinitionId)->ShieldMeshTransform;
	const FName Back = Rig.Hero->ShieldBackBone;

	TestTrue(TEXT("holstered: on the body"), Shield->GetAttachParent() == Rig.Hero->GetMesh());
	TestEqual(TEXT("holstered: on the back bone"), Shield->GetAttachSocketName(), Back);
	TestTrue(TEXT("holstered: back offset over the item transform"), Shield->GetRelativeLocation().Equals((Item * Rig.Hero->ShieldBackOffset).GetLocation(), 0.01f));

	const auto FinishMove = [&Rig]()
	{
		FLatentActionManager& Latent = Rig.World->GetLatentActionManager();
		Latent.BeginFrame();
		Latent.ProcessLatentActions(nullptr, 1.f);
	};
	FinishMove();
	const FVector BackLocation = Shield->GetComponentLocation();
	Rig.Hero->SetShieldOnBack(false);
	TestTrue(TEXT("drawn: starts from the back instead of jumping"), Shield->GetComponentLocation().Equals(BackLocation, 0.1f));
	FinishMove();
	TestEqual(TEXT("drawn: on the arm"), Shield->GetAttachSocketName(), FName(TEXT("MagicShieldSocket")));
	TestTrue(TEXT("drawn: item transform"), Shield->GetRelativeLocation().Equals(Item.GetLocation(), 0.01f));
	TestEqual(TEXT("drawn: item scale kept"), Shield->GetRelativeScale3D(), Item.GetScale3D());

	Rig.Hero->SetShieldOnBack(true);
	TestEqual(TEXT("holstered again"), Shield->GetAttachSocketName(), Back);

	// 무기를 쥐기 전에 꺼내기가 끊기면 방패도 등으로 돌아간다
	UAnimNotifyState_ShieldPlacement* Placement = NewObject<UAnimNotifyState_ShieldPlacement>();
	Placement->NotifyBegin(Rig.Hero->GetMesh(), nullptr, 1.f, FAnimNotifyEventReference());
	TestEqual(TEXT("drawing: the shield goes first"), Shield->GetAttachSocketName(), FName(TEXT("MagicShieldSocket")));
	Placement->NotifyEnd(Rig.Hero->GetMesh(), nullptr, FAnimNotifyEventReference());
	TestEqual(TEXT("cut short: back with the weapon"), Shield->GetAttachSocketName(), Back);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipLoadTierTest, "DungeonCrawler.Equipment.LoadTier",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipLoadTierTest::RunTest(const FString& Parameters)
{
	using namespace WarriorEquipLoad;
	TestTrue(TEXT("empty is light"), GetTier(0.f) == EWarriorEquipLoad::Light);
	TestTrue(TEXT("just under 30%"), GetTier(17.9f) == EWarriorEquipLoad::Light);
	TestTrue(TEXT("30% is medium"), GetTier(18.f) == EWarriorEquipLoad::Medium);
	TestTrue(TEXT("just under 70%"), GetTier(41.9f) == EWarriorEquipLoad::Medium);
	TestTrue(TEXT("70% is heavy"), GetTier(42.f) == EWarriorEquipLoad::Heavy);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEquipLoadPicksRollTest, "DungeonCrawler.Equipment.LoadPicksRoll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEquipLoadPicksRollTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	UAnimMontage* Medium = NewObject<UAnimMontage>();
	UAnimMontage* Light = NewObject<UAnimMontage>();
	UAnimMontage* Heavy = NewObject<UAnimMontage>();
	TestTrue(TEXT("nothing worn rolls light"), Rig.Combat()->GetRollMontageOr(Medium, Light, Heavy) == Light);
	TestTrue(TEXT("a missing tier falls back to medium"), Rig.Combat()->GetRollMontageOr(Medium, nullptr, Heavy) == Medium);

	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Greatsword")));
	TestTrue(TEXT("a great weapon alone is medium"), Rig.Combat()->GetEquipLoad() == EWarriorEquipLoad::Medium);
	TestTrue(TEXT("sheathed weapon uses the shared medium roll"), Rig.Combat()->GetRollMontageOr(Medium, Light, Heavy) == Medium);

	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Chest_Plate")));
	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Helm_Iron")));
	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Hands_Iron")));
	Rig.Equipment()->Equip(MakeCommonItem(TEXT("DA_Item_Legs_Chain")));
	TestTrue(TEXT("plate and a greatsword are heavy"), Rig.Combat()->GetEquipLoad() == EWarriorEquipLoad::Heavy);
	TestTrue(TEXT("heavy roll"), Rig.Combat()->GetRollMontageOr(Medium, Light, Heavy) == Heavy);

	Rig.Equipment()->Unequip(WarriorGameplayTags::Item_Slot_Chest);
	TestTrue(TEXT("taking the plate off is medium again"), Rig.Combat()->GetEquipLoad() == EWarriorEquipLoad::Medium);

	const FWarriorItemInstance Plate = MakeCommonItem(TEXT("DA_Item_Chest_Plate"));
	TestTrue(TEXT("plate fits in the bag"), Rig.Hero->GetHeroInventoryComponent()->AddToBag(Plate));
	TestTrue(TEXT("carrying the plate in the bag weighs the same"), Rig.Combat()->GetEquipLoad() == EWarriorEquipLoad::Heavy);
	Rig.Hero->GetHeroInventoryComponent()->DropFromBag(Plate.InstanceId);
	TestTrue(TEXT("dropping it lightens the load"), Rig.Combat()->GetEquipLoad() == EWarriorEquipLoad::Medium);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRollInvincibleTest, "DungeonCrawler.Equipment.RollIsInvincibleOnlyAtFirst",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRollInvincibleTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	UAbilitySystemComponent* ASC = Rig.Hero->GetAbilitySystemComponent();
	const auto IsInvincible = [ASC]() { return ASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Invincible); };
	const auto Advance = [&Rig](float Seconds)
	{
		// 타이머 매니저는 같은 엔진 프레임에 두 번 돌지 않고, 효과 만료는 월드 시간으로 판정한다
		++GFrameCounter;
		Rig.World->TimeSeconds += Seconds;
		Rig.World->GetTimerManager().Tick(Seconds);
	};

	TestFalse(TEXT("not before the roll"), IsInvincible());
	ASC->AddLooseGameplayTag(WarriorGameplayTags::Player_Status_Rolling);
	TestTrue(TEXT("invincible as the roll starts"), IsInvincible());
	// 새로 건 타이머는 첫 Tick에서 활성화만 된다
	Advance(0.f);
	Advance(0.4f);
	TestTrue(TEXT("still at 12 frames when light"), IsInvincible());
	Advance(0.1f);
	TestFalse(TEXT("over at 15 frames, still rolling"), IsInvincible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorRollDirectionTest, "DungeonCrawler.Equipment.RollFollowsHeldMoveKey",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorRollDirectionTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	Rig.Hero->SetActorRotation(FRotator(0.f, 90.f, 0.f));
	TestTrue(TEXT("no key: away from where the body faces"), Rig.Hero->GetRollDirection().Equals(-FVector::YAxisVector, 0.01f));
	UAnimMontage* Roll = NewObject<UAnimMontage>();
	UAnimMontage* Backstep = NewObject<UAnimMontage>();
	FindFProperty<FObjectProperty>(UHeroCombatComponent::StaticClass(), TEXT("BackstepMontage"))->SetObjectPropertyValue_InContainer(Rig.Combat(), Backstep);
	TestTrue(TEXT("no key: steps back"), Rig.Combat()->IsBackstep() && Rig.Combat()->GetRollMontageOr(Roll, nullptr, nullptr) == Backstep);
	TestTrue(TEXT("a backstep is shorter than a roll"), Rig.Combat()->GetRollDistance() < WarriorEquipLoad::GetRollDistance(EWarriorEquipLoad::Heavy));

	UDataAsset_InputConfig* InputConfig = LoadObject<UDataAsset_InputConfig>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/DA_InputConfig.DA_InputConfig"));
	FindFProperty<FObjectProperty>(AWarriorHeroCharacter::StaticClass(), TEXT("InputConfigDataAsset"))->SetObjectPropertyValue_InContainer(Rig.Hero, InputConfig);
	const UInputAction* MoveAction = InputConfig->FindNativeInputActionByTag(WarriorGameplayTags::InputTag_Move);
	APlayerController* Controller = Rig.World->SpawnActor<APlayerController>();
	UEnhancedPlayerInput* PlayerInput = NewObject<UEnhancedPlayerInput>(Controller);
	Controller->PlayerInput = PlayerInput;
	Controller->SetControlRotation(FRotator(-20.f, 90.f, 0.f));
	Rig.Hero->Controller = Controller;
	const auto PressMoveKey = [&](const FVector2D& Key)
	{
		++GFrameCounter;
		PlayerInput->InjectInputForAction(MoveAction, FInputActionValue(Key));
		PlayerInput->ProcessInputStack({}, 1.f / 30.f, false);
	};

	PressMoveKey(FVector2D(0.f, -1.f));
	TestTrue(TEXT("back key: away from the camera's facing"), Rig.Hero->GetRollDirection().Equals(-FVector::YAxisVector, 0.01f));
	TestTrue(TEXT("with a key it is a roll"), !Rig.Combat()->IsBackstep() && Rig.Combat()->GetRollMontageOr(Roll, nullptr, nullptr) == Roll);

	// 앞으로 걷던 프레임의 이동이 남아 있어도 지금 눌린 키를 따른다
	Rig.Hero->AddMovementInput(FVector::YAxisVector);
	Rig.Hero->ConsumeMovementInputVector();
	PressMoveKey(FVector2D(1.f, 0.f));
	TestTrue(TEXT("right key pressed together with the roll"), Rig.Hero->GetRollDirection().Equals(-FVector::XAxisVector, 0.01f));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
