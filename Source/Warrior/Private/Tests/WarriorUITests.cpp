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
#include "Materials/MaterialInstanceConstant.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUISkinFallbackTest, "DungeonCrawler.UI.SkinBrushFallsBackToColor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUISkinFallbackTest::RunTest(const FString& Parameters)
{
	// 텍스처 팩이 없는 클론에서는 머티리얼만 있고 덮어쓴 텍스처가 비어 부모의 기본 텍스처가 나온다
	UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DungeonCrawler/UI/Skin/M_UI_Skin.M_UI_Skin"));
	UMaterialInstanceConstant* NoTexture = NewObject<UMaterialInstanceConstant>(CreatePackage(TEXT("/Game/DungeonCrawler/UI/Skin/MI_UI_NoTexture")), TEXT("MI_UI_NoTexture"));
	NoTexture->SetParentEditorOnly(Parent);

	const FLinearColor Fallback(0.1f, 0.2f, 0.3f);
	const FSlateBrush Panel = WarriorUI::MakeSkinBrush(TEXT("NoTexture"), FVector2D(64.f, 64.f), FMargin(0.1f), Fallback);
	TestNull(TEXT("no resource"), Panel.GetResourceObject());
	TestTrue(TEXT("still drawn"), Panel.DrawAs != ESlateBrushDrawType::NoDrawType);
	TestEqual(TEXT("fallback color"), Panel.TintColor.GetSpecifiedColor(), Fallback);

	const FSlateBrush Frame = WarriorUI::MakeSkinBrush(TEXT("NoTexture"), FVector2D(64.f, 64.f), FMargin(0.1f), FLinearColor::Transparent);
	TestTrue(TEXT("transparent fallback draws nothing"), Frame.DrawAs == ESlateBrushDrawType::NoDrawType);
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

	FWarriorItemInstance Worn = MakeUIItem(TEXT("DA_Item_Helm_Test"));
	Worn.Affixes = { { WarriorGameplayTags::Stat_MaxHealth, 15.f }, { WarriorGameplayTags::Stat_AttackSpeed, 0.05f } };
	TMap<FString, FWarriorStatLine> Lines;
	for (const FWarriorStatLine& Line : WarriorItemDisplay::GetStatLines(Helm, &Worn))
	{
		Lines.Add(Line.Text.ToString(), Line);
	}
	const auto TestChange = [this, &Lines](const TCHAR* Text, const TCHAR* Change, bool bBetter)
	{
		const FWarriorStatLine* Line = Lines.Find(Text);
		if (TestNotNull(Text, Line))
		{
			TestEqual(FString(Text) + TEXT(" change"), Line->Change.ToString(), FString(Change));
			TestTrue(FString(Text) + TEXT(" direction"), Line->Change.IsEmpty() || Line->bBetter == bBetter);
		}
	};
	TestChange(TEXT("공격력 +3"), TEXT("▲ 3"), true);
	TestChange(TEXT("최대 체력 +25"), TEXT("▼ 10"), false);
	TestChange(TEXT("방어력 +5"), TEXT(""), true);
	TestChange(TEXT("이동 속도 +4%"), TEXT("▲ 4%"), true);
	TestChange(TEXT("공격 속도 +0%"), TEXT("▼ 5%"), false);

	TestEqual(TEXT("load line"), WarriorItemDisplay::DescribeEquipLoad(25.5f).ToString(), FString(TEXT("무게 25.5 / 60 (42%) · 보통 · 이동 -5%")));
	TestEqual(TEXT("light load has no penalty"), WarriorItemDisplay::DescribeEquipLoad(3.f).ToString(), FString(TEXT("무게 3 / 60 (5%) · 가벼움")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUIBossBarRangeTest, "DungeonCrawler.UI.BossBarOnlyNearTheBoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUIBossBarRangeTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("giant notices at 32m"), UEnemyUIComponent::IsCloseEnoughForScreenWidget(3200.f));
	TestFalse(TEXT("gone after running away"), UEnemyUIComponent::IsCloseEnoughForScreenWidget(5000.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUIHideHeroNearCameraTest, "DungeonCrawler.UI.HeroHidesWhenCameraIsClose",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUIHideHeroNearCameraTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("normal camera distance"), AWarriorHeroCharacter::ShouldHideFromCamera(false, 217.f));
	TestFalse(TEXT("back against a wall, seen from above"), AWarriorHeroCharacter::ShouldHideFromCamera(false, 95.f));
	TestTrue(TEXT("inside the body"), AWarriorHeroCharacter::ShouldHideFromCamera(false, 50.f));
	TestTrue(TEXT("stays hidden at the edge"), AWarriorHeroCharacter::ShouldHideFromCamera(true, 78.f));
	TestFalse(TEXT("stays visible at the edge"), AWarriorHeroCharacter::ShouldHideFromCamera(false, 78.f));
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
