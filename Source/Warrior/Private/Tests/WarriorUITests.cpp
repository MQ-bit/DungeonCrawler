#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemDisplay.h"
#include "Widgets/WarriorStashSelection.h"
#include "WarriorGameplayTags.h"
#include "Tests/WarriorTestRig.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestPercentListener.h"
#include "Components/UI/EnemyUIComponent.h"
#include "Widgets/WarriorWidgetBase.h"
#include "Widgets/WarriorUIHelpers.h"

namespace
{
	FWarriorItemInstance MakeUIItem(const TCHAR* DefinitionName)
	{
		FWarriorItemInstance Item;
		Item.InstanceId = FGuid::NewGuid();
		Item.DefinitionId = FPrimaryAssetId(UWarriorItemDefinition::ItemAssetType, DefinitionName);
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUILateEnemyWidgetGetsHealthTest, "DungeonCrawler.UI.LateEnemyWidgetGetsCurrentHealth",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUILateEnemyWidgetGetsHealthTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestEnemyCharacter* Enemy = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
	UAbilitySystemComponent* ASC = Enemy->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Enemy, Enemy);
	ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 200.f);
	ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 150.f);

	UWarriorTestPercentListener* Listener = NewObject<UWarriorTestPercentListener>();
	Enemy->GetEnemyUIComponent()->OnCurrentHealthChanged.AddDynamic(Listener, &UWarriorTestPercentListener::OnPercentChanged);

	NewObject<UWarriorWidgetBase>(GetTransientPackage())->InitEnemyCreatedWidget(Enemy);
	TestEqual(TEXT("widget created after health was set still gets it"), Listener->LastPercent, 0.75f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUICloseKeyIgnoresRepeatTest, "DungeonCrawler.UI.CloseKeyIgnoresRepeat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUICloseKeyIgnoresRepeatTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("tab press closes"), WarriorUI::IsCloseKey(FKeyEvent(EKeys::Tab, FModifierKeysState(), 0, false, 0, 0)));
	TestTrue(TEXT("escape press closes"), WarriorUI::IsCloseKey(FKeyEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0)));
	TestFalse(TEXT("held tab repeat does not close"), WarriorUI::IsCloseKey(FKeyEvent(EKeys::Tab, FModifierKeysState(), 0, true, 0, 0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUIDescribeStatsTextTest, "DungeonCrawler.UI.DescribeStatsText",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUIDescribeStatsTextTest::RunTest(const FString& Parameters)
{
	// 투구 테스트 아이템의 기본 스탯: 최대 체력 20, 방어력 5
	FWarriorItemInstance Helm = MakeUIItem(TEXT("DA_Item_Helm_Test"));
	Helm.Affixes = { { WarriorGameplayTags::Stat_AttackPower, 3.f }, { WarriorGameplayTags::Stat_MovementSpeed, 0.04f }, { WarriorGameplayTags::Stat_MaxHealth, 5.f } };

	const FString Text = WarriorItemDisplay::DescribeStats(Helm).ToString();
	TestTrue(TEXT("attack line: ") + Text, Text.Contains(TEXT("공격력 +3")));
	TestTrue(TEXT("speed as percent: ") + Text, Text.Contains(TEXT("이동 속도 +4%")));
	TestTrue(TEXT("base and affix summed: ") + Text, Text.Contains(TEXT("최대 체력 +25")));
	TestTrue(TEXT("base only stat: ") + Text, Text.Contains(TEXT("방어력 +5")));

	const FString WeaponText = WarriorItemDisplay::DescribeStats(MakeUIItem(TEXT("DA_Item_Weapon_Test"))).ToString();
	TestTrue(TEXT("weapon damage first: ") + WeaponText, WeaponText.StartsWith(TEXT("기본 데미지")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUIStashSlotOptionsTest, "DungeonCrawler.UI.StashSlotOptions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUIStashSlotOptionsTest::RunTest(const FString& Parameters)
{
	// 부위마다 목록을 만들 때 한 번씩
	AddExpectedMessage(TEXT("Item definition not found"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	const FWarriorItemInstance Helm = MakeUIItem(TEXT("DA_Item_Helm_Test"));
	const FWarriorItemInstance Legs = MakeUIItem(TEXT("DA_Item_Legs_Test"));
	const FWarriorItemInstance Heavy = MakeUIItem(TEXT("DA_Item_Weapon_Test_Heavy"));
	const TArray<FWarriorItemInstance> Stash = { Helm, MakeUIItem(TEXT("DA_Item_DoesNotExist")), Legs, Heavy };

	const TArray<TOptional<FWarriorItemInstance>> Head = WarriorStashSelection::BuildSlotOptions(Stash, WarriorGameplayTags::Item_Slot_Head);
	if (TestEqual(TEXT("head options"), Head.Num(), 2))
	{
		TestFalse(TEXT("first is none"), Head[0].IsSet());
		TestTrue(TEXT("then helm"), Head[1].IsSet() && Head[1]->InstanceId == Helm.InstanceId);
	}

	const TArray<TOptional<FWarriorItemInstance>> Weapon = WarriorStashSelection::BuildSlotOptions(Stash, WarriorGameplayTags::Item_Slot_Weapon);
	if (TestEqual(TEXT("weapon options"), Weapon.Num(), 2))
	{
		TestFalse(TEXT("first is the starter"), Weapon[0].IsSet());
		TestTrue(TEXT("then heavy"), Weapon[1].IsSet() && Weapon[1]->InstanceId == Heavy.InstanceId);
	}
	return true;
}

#endif
