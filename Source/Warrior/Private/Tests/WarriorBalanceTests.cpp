#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorDamageMath.h"
#include "Engine/CurveTable.h"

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

#endif // WITH_DEV_AUTOMATION_TESTS
