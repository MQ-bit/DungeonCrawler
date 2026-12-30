#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorDamageMath.h"
#include "Animation/AnimMontage.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Engine/CurveTable.h"
#include "Items/WarriorItemDefinition.h"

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

	// 다음 타는 앞 몽타주가 풀리기 시작할 때 나가므로, 한 타에 드는 시간은 길이 ÷ 재생 배율 − 블렌드 아웃이다
	float LightComboSeconds(FAutomationTestBase& Test, const TCHAR* WeaponName, int32 Hits = 4)
	{
		float Seconds = 0.f;
		for (int32 Index = 1; Index <= Hits; ++Index)
		{
			const FString Name = FString::Printf(TEXT("AM_Hero_%s_LightAttack_%d"), WeaponName, Index);
			const UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, *FString::Printf(TEXT("/Game/PlayerCharacter/Montages/LightAttacks/%s.%s"), *Name, *Name));
			if (!Test.TestNotNull(*Name, Montage))
			{
				return 0.f;
			}
			Seconds += Montage->GetPlayLength() / Montage->RateScale - Montage->BlendOut.GetBlendTime();
		}
		return Seconds;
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
	const UCurveTable* Hero = LoadObject<UCurveTable>(nullptr, TEXT("/Game/PlayerCharacter/GamePlayEffect/CT_HeroStats.CT_HeroStats"));
	const UCurveTable* Axe = LoadObject<UCurveTable>(nullptr, TEXT("/Game/PlayerCharacter/HeroWeapon/CT_HeroWeaponStats.CT_HeroWeaponStats"));
	const UCurveTable* Guardian = LoadObject<UCurveTable>(nullptr, TEXT("/Game/EnemyCharacter/Gruntling/GameplayEffect/CT_GuardianStats.CT_GuardianStats"));
	const UCurveTable* Glacer = LoadObject<UCurveTable>(nullptr, TEXT("/Game/EnemyCharacter/Gruntling/GameplayEffect/CT_GlacerStats.CT_GlacerStats"));
	const UCurveTable* Giant = LoadObject<UCurveTable>(nullptr, TEXT("/Game/EnemyCharacter/FrostGiant/GameplayEffect/CT_FrostGiant.CT_FrostGiant"));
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
	const UWarriorItemDefinition* Axe = LoadObject<UWarriorItemDefinition>(nullptr, TEXT("/Game/Items/Definitions/DA_Item_Axe_Starter.DA_Item_Axe_Starter"));
	const UWarriorItemDefinition* Greatsword = LoadObject<UWarriorItemDefinition>(nullptr, TEXT("/Game/Items/Definitions/DA_Item_Greatsword.DA_Item_Greatsword"));
	if (!TestNotNull(TEXT("DA_Item_Axe_Starter"), Axe) || !TestNotNull(TEXT("DA_Item_Greatsword"), Greatsword))
	{
		return true;
	}

	const float AxeSeconds = LightComboSeconds(*this, TEXT("Axe"));
	const float GreatswordSeconds = LightComboSeconds(*this, TEXT("Greatsword"));
	if (AxeSeconds <= 0.f || GreatswordSeconds <= 0.f || Axe->WeaponBaseDamage <= 0.f)
	{
		return true;
	}

	const float Ratio = (Greatsword->WeaponBaseDamage / GreatswordSeconds) / (Axe->WeaponBaseDamage / AxeSeconds);
	TestTrue(FString::Printf(TEXT("Greatsword light DPS is %.3fx axe (damage %.0f vs %.0f, combo %.2fs vs %.2fs)"), Ratio, Greatsword->WeaponBaseDamage,
				 Axe->WeaponBaseDamage, GreatswordSeconds, AxeSeconds),
		Ratio >= 1.1f && Ratio <= 1.25f);
	return true;
}

/**
 * 창 두 자루의 약공격 초당 피해를 기본 도끼와 견준다(창 설계 7절).
 * 짧은 창은 방패를 그대로 쓰므로 도끼와 같은 폭, 긴 창은 방패를 못 쓰므로 대검과 같은 폭이다.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBalanceSpearDpsTest, "DungeonCrawler.Balance.SpearLightDpsVsAxe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBalanceSpearDpsTest::RunTest(const FString& Parameters)
{
	const UWarriorItemDefinition* Axe = LoadObject<UWarriorItemDefinition>(nullptr, TEXT("/Game/Items/Definitions/DA_Item_Axe_Starter.DA_Item_Axe_Starter"));
	const float AxeSeconds = LightComboSeconds(*this, TEXT("Axe"));
	if (!TestNotNull(TEXT("DA_Item_Axe_Starter"), Axe) || AxeSeconds <= 0.f || Axe->WeaponBaseDamage <= 0.f)
	{
		return true;
	}
	const float AxeDps = Axe->WeaponBaseDamage * 4.f / AxeSeconds;

	struct FCase { const TCHAR* Item; const TCHAR* Montages; int32 Hits; float Min; float Max; };
	for (const FCase& Case : { FCase{TEXT("DA_Item_Spear_Short"), TEXT("SpearShort"), 2, 0.9f, 1.1f}, FCase{TEXT("DA_Item_Spear_Long"), TEXT("SpearLong"), 3, 1.1f, 1.25f} })
	{
		const UWarriorItemDefinition* Spear = LoadObject<UWarriorItemDefinition>(nullptr, *FString::Printf(TEXT("/Game/Items/Definitions/%s.%s"), Case.Item, Case.Item));
		const float Seconds = LightComboSeconds(*this, Case.Montages, Case.Hits);
		if (!TestNotNull(Case.Item, Spear) || Seconds <= 0.f)
		{
			continue;
		}
		const float Ratio = Spear->WeaponBaseDamage * Case.Hits / Seconds / AxeDps;
		TestTrue(FString::Printf(TEXT("%s light DPS is %.3fx axe (damage %.0f x %d in %.2fs)"), Case.Item, Ratio, Spear->WeaponBaseDamage, Case.Hits, Seconds),
			Ratio >= Case.Min && Ratio <= Case.Max);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorBalanceGreatswordReachTest, "DungeonCrawler.Balance.GreatswordLungeReach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorBalanceGreatswordReachTest::RunTest(const FString& Parameters)
{
	// 약공격 첫 타는 40cm쯤 나갔다가 돌아온다. 끝 위치로 재면 멈춤 거리가 듣지 않는다.
	const UAnimMontage* Light = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/PlayerCharacter/Montages/LightAttacks/AM_Hero_Greatsword_LightAttack_1.AM_Hero_Greatsword_LightAttack_1"));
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
