#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorDamageMath.h"
#include "AnimNotifies/WarriorAnimNotifies.h"
#include "Animation/AnimMontage.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Engine/CurveTable.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/Weapons/WarriorHeroWeapon.h"

namespace
{
	constexpr float HeroLevel = 1.f;
	constexpr float NormalEnemyLevel = 2.f;

	float EvalRow(const UCurveTable* Table, const TCHAR* RowName, float Level)
	{
		const FRealCurve* Curve = Table ? Table->FindCurve(FName(RowName), TEXT("WarriorBalanceTests")) : nullptr;
		return Curve ? Curve->Eval(Level) : 0.f;
	}

	bool WithinTenPercent(float Actual, float Expected)
	{
		return FMath::Abs(Actual - Expected) <= Expected * 0.1f;
	}

	// 콤보 이음 지점이 있으면 거기서 다음 타가 나간다. 없으면(마지막 타) 몽타주가 풀리기 시작할 때다.
	float LightComboSeconds(FAutomationTestBase& Test, const TCHAR* WeaponName, int32 Hits = 4)
	{
		float Seconds = 0.f;
		for (int32 Index = 1; Index <= Hits; ++Index)
		{
			const FString Name = FString::Printf(TEXT("AM_Hero_%s_LightAttack_%d"), WeaponName, Index);
			const UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, *FString::Printf(TEXT("/Game/DungeonCrawler/Characters/Hero/Montages/LightAttacks/%s.%s"), *Name, *Name));
			if (!Test.TestNotNull(*Name, Montage))
			{
				return 0.f;
			}
			const FAnimNotifyEvent* Link = Montage->Notifies.FindByPredicate([](const FAnimNotifyEvent& Event)
			{
				return Event.Notify && Event.Notify->IsA<UAnimNotify_ComboLink>();
			});
			const float BlendOutLead = Montage->BlendOutTriggerTime >= 0.f ? Montage->BlendOutTriggerTime : Montage->BlendOut.GetBlendTime();
			Seconds += Link ? Link->GetTriggerTime() / Montage->RateScale : Montage->GetPlayLength() / Montage->RateScale - BlendOutLead;
		}
		return Seconds;
	}

	// 적의 체력을 맞춰 둔 기준. 2026-12-30까지의 기본 도끼는 피해 34로 네 타에 5.85초가 걸렸다.
	constexpr float BaselineAxeDps = 34.f * 4.f / 5.85f;

	float LightDamage(const UWarriorItemDefinition* Weapon, bool bUnshielded = false)
	{
		const AWarriorHeroWeapon* Defaults = Weapon->WeaponClass.LoadSynchronous()->GetDefaultObject<AWarriorHeroWeapon>();
		return Weapon->WeaponBaseDamage * (bUnshielded ? Defaults->UnshieldedWeaponData : Defaults->HeroWeaponData).DamageScale;
	}
}

/**
 * 새 데미지 공식으로 바꾼 뒤에도 Normal 난이도 수치가 기존 공식의 ±10% 안에 있는지 커브 데이터로 확인한다.
 * 기준값은 바꾸기 전 커브(주인공 레벨 3, 적 레벨 2)에 기존 공식 BaseDamage × Atk ÷ Def를 넣어 구했다.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBalanceNormalDamageTest, "DungeonCrawler.Balance.NormalDamageMatchesBaseline",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBalanceNormalDamageTest::RunTest(const FString& Parameters)
{
	const UCurveTable* Hero = LoadObject<UCurveTable>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/GamePlayEffect/CT_HeroStats.CT_HeroStats"));
	const UCurveTable* Axe = LoadObject<UCurveTable>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/HeroWeapon/CT_HeroWeaponStats.CT_HeroWeaponStats"));
	const UCurveTable* Guardian = LoadObject<UCurveTable>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Enemies/Gruntling/GameplayEffect/CT_GuardianStats.CT_GuardianStats"));
	const UCurveTable* Glacer = LoadObject<UCurveTable>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Enemies/Gruntling/GameplayEffect/CT_GlacerStats.CT_GlacerStats"));
	const UCurveTable* Giant = LoadObject<UCurveTable>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Enemies/FrostGiant/GameplayEffect/CT_FrostGiant.CT_FrostGiant"));
	if (!TestNotNull(TEXT("CT_HeroStats"), Hero) || !TestNotNull(TEXT("CT_HeroWeaponStats"), Axe) || !TestNotNull(TEXT("CT_GuardianStats"), Guardian)
		|| !TestNotNull(TEXT("CT_GlacerStats"), Glacer) || !TestNotNull(TEXT("CT_FrostGiant"), Giant))
	{
		return true;
	}

	const float AxeDamage = EvalRow(Axe, TEXT("Hero.Axe.BaseDamage"), HeroLevel);
	const float HeroAttack = EvalRow(Hero, TEXT("Hero.AttackPower"), HeroLevel);
	const float HeroDefense = EvalRow(Hero, TEXT("Hero.DefensePower"), HeroLevel);

	struct FCase { const TCHAR* Name; float Actual; float Baseline; };
	const FCase Cases[] = {
		{TEXT("Hero light hit -> Guardian"), WarriorDamageMath::ComputeFinalDamage(AxeDamage, HeroAttack, 1.f, EvalRow(Guardian, TEXT("Guardian.DefensePower"), NormalEnemyLevel)), 29.565f},
		{TEXT("Hero light hit -> Glacer"), WarriorDamageMath::ComputeFinalDamage(AxeDamage, HeroAttack, 1.f, EvalRow(Glacer, TEXT("Glacer.DefensePower"), NormalEnemyLevel)), 27.2f},
		{TEXT("Hero light hit -> Giant"), WarriorDamageMath::ComputeFinalDamage(AxeDamage, HeroAttack, 1.f, EvalRow(Giant, TEXT("Giant.DefensePower"), NormalEnemyLevel)), 9.714f},
		{TEXT("Guardian melee -> Hero"), WarriorDamageMath::ComputeFinalDamage(EvalRow(Guardian, TEXT("Guardian.BaseDamage"), NormalEnemyLevel), EvalRow(Guardian, TEXT("Guardian.AttackPower"), NormalEnemyLevel), 1.f, HeroDefense), 5.1f},
		{TEXT("Glacer melee -> Hero"), WarriorDamageMath::ComputeFinalDamage(EvalRow(Glacer, TEXT("Glacer.BaseDamage"), NormalEnemyLevel), EvalRow(Glacer, TEXT("Glacer.AttackPower"), NormalEnemyLevel), 1.f, HeroDefense), 6.96f},
		{TEXT("Glacer projectile -> Hero"), WarriorDamageMath::ComputeFinalDamage(EvalRow(Glacer, TEXT("Glacer.ProjectileDamage"), NormalEnemyLevel), EvalRow(Glacer, TEXT("Glacer.AttackPower"), NormalEnemyLevel), 1.f, HeroDefense), 9.6f},
		{TEXT("Giant melee -> Hero"), WarriorDamageMath::ComputeFinalDamage(EvalRow(Giant, TEXT("Giant.BaseDamage"), NormalEnemyLevel), EvalRow(Giant, TEXT("Giant.AttackPower"), NormalEnemyLevel), 1.f, HeroDefense), 38.233f}
	};
	for (const FCase& Case : Cases)
	{
		TestTrue(FString::Printf(TEXT("%s: %.2f vs baseline %.2f"), Case.Name, Case.Actual, Case.Baseline), WithinTenPercent(Case.Actual, Case.Baseline));
	}
	return true;
}

/**
 * 대검 약공격 4타 한 바퀴의 초당 피해가 기본 도끼의 1.1~1.25배인지 확인한다(대검 설계 9절).
 * 대검은 방패 돌진과 방패 막기를 못 쓰는 만큼만 더 세야 한다.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBalanceGreatswordDpsTest, "DungeonCrawler.Balance.GreatswordLightDpsVsAxe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBalanceGreatswordDpsTest::RunTest(const FString& Parameters)
{
	const UWarriorItemDefinition* Greatsword = LoadObject<UWarriorItemDefinition>(nullptr, TEXT("/Game/DungeonCrawler/Items/Definitions/DA_Item_Greatsword.DA_Item_Greatsword"));
	const float Seconds = LightComboSeconds(*this, TEXT("Greatsword"));
	if (!TestNotNull(TEXT("DA_Item_Greatsword"), Greatsword) || Seconds <= 0.f)
	{
		return true;
	}

	const float Ratio = LightDamage(Greatsword) * 4.f / Seconds / BaselineAxeDps;
	TestTrue(FString::Printf(TEXT("Greatsword light DPS is %.3fx axe (damage %.1f x 4 in %.2fs)"), Ratio, LightDamage(Greatsword), Seconds),
		Ratio >= 1.1f && Ratio <= 1.25f);
	return true;
}

/**
 * 무기군의 약공격 초당 피해를 기본 도끼와 견준다(무기군 설계 4절).
 * 방패와 함께 0.9~1.1배, 방패 없이 1.0~1.2배, 방패를 못 드는 대형 무기 1.1~1.25배다.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBalanceWeaponFamilyDpsTest, "DungeonCrawler.Balance.WeaponFamilyLightDpsVsAxe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBalanceWeaponFamilyDpsTest::RunTest(const FString& Parameters)
{
	enum class EGrip { Shielded, Unshielded, Great };
	struct FCase { const TCHAR* Item; const TCHAR* Montages; int32 Hits; EGrip Grip; };
	const FCase Cases[] = {
		{ TEXT("DA_Item_Sword"), TEXT("Sword"), 3, EGrip::Shielded },
		{ TEXT("DA_Item_Sword"), TEXT("SwordUnshielded"), 4, EGrip::Unshielded },
		{ TEXT("DA_Item_Spear_Short"), TEXT("SpearShort"), 2, EGrip::Shielded },
		{ TEXT("DA_Item_Spear_Short"), TEXT("SpearUnshielded"), 3, EGrip::Unshielded },
		{ TEXT("DA_Item_Spear_Long"), TEXT("SpearLong"), 3, EGrip::Great },
		{ TEXT("DA_Item_Axe_Starter"), TEXT("Axe"), 4, EGrip::Shielded },
		{ TEXT("DA_Item_Axe_Starter"), TEXT("AxeUnshielded"), 4, EGrip::Unshielded },
		{ TEXT("DA_Item_Axe_Heavy"), TEXT("Axe"), 4, EGrip::Shielded },
		{ TEXT("DA_Item_Axe_Heavy"), TEXT("AxeUnshielded"), 4, EGrip::Unshielded },
		{ TEXT("DA_Item_GreatAxe"), TEXT("GreatAxe"), 3, EGrip::Great },
	};
	for (const FCase& Case : Cases)
	{
		const UWarriorItemDefinition* Weapon = LoadObject<UWarriorItemDefinition>(nullptr, *FString::Printf(TEXT("/Game/DungeonCrawler/Items/Definitions/%s.%s"), Case.Item, Case.Item));
		const float Seconds = LightComboSeconds(*this, Case.Montages, Case.Hits);
		if (!TestNotNull(Case.Item, Weapon) || Seconds <= 0.f)
		{
			continue;
		}
		const float Damage = LightDamage(Weapon, Case.Grip == EGrip::Unshielded);
		const float Ratio = Damage * Case.Hits / Seconds / BaselineAxeDps;
		const float Min = Case.Grip == EGrip::Shielded ? 0.9f : Case.Grip == EGrip::Unshielded ? 1.f : 1.1f;
		const float Max = Case.Grip == EGrip::Shielded ? 1.1f : Case.Grip == EGrip::Unshielded ? 1.2f : 1.25f;
		TestTrue(FString::Printf(TEXT("%s (%s) light DPS is %.3fx axe (damage %.1f x %d in %.2fs)"), Case.Item, Case.Montages, Ratio, Damage, Case.Hits, Seconds),
			Ratio >= Min && Ratio <= Max);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBalanceGreatswordReachTest, "DungeonCrawler.Balance.GreatswordLungeReach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBalanceGreatswordReachTest::RunTest(const FString& Parameters)
{
	// 약공격 첫 타는 40cm쯤 나갔다가 돌아온다. 끝 위치로 재면 멈춤 거리가 듣지 않는다.
	const UAnimMontage* Light = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/Montages/LightAttacks/AM_Hero_Greatsword_LightAttack_1.AM_Hero_Greatsword_LightAttack_1"));
	if (!TestNotNull(TEXT("AM_Hero_Greatsword_LightAttack_1"), Light))
	{
		return true;
	}
	const float Net = Light->ExtractRootMotionFromTrackRange(0.f, Light->GetPlayLength(), FAnimExtractContext()).GetTranslation().Size2D();
	const float Reach = AWarriorHeroCharacter::ComputeMontageReach(Light);
	TestTrue(FString::Printf(TEXT("reach %.1f is the farthest point, past the end position %.1f"), Reach, Net), Reach > 30.f && Reach > Net + 10.f);
	TestEqual(TEXT("no montage"), AWarriorHeroCharacter::ComputeMontageReach(nullptr), 0.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
