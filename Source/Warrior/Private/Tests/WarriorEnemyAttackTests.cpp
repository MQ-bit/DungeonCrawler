#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifies/AnimNotifyState_DisableRootMotion.h"
#include "Components/BoxComponent.h"
#include "Components/Combat/EnemyCombatComponent.h"
#include "Controllers/WarriorAIController.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEnemyLungeScaleTest, "DungeonCrawler.Enemy.MeleeLungeStopsShortOfTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEnemyLungeScaleTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("300 of travel from 280 away, stopping 130 short: half"), AWarriorEnemyCharacter::ComputeMeleeLungeScale(280.f, 130.f, 300.f), 0.5f);
	TestEqual(TEXT("already closer than the stop distance: stay in place"), AWarriorEnemyCharacter::ComputeMeleeLungeScale(100.f, 130.f, 300.f), 0.f);
	TestEqual(TEXT("far target: stretched only up to the cap"), AWarriorEnemyCharacter::ComputeMeleeLungeScale(1000.f, 130.f, 100.f), 1.3f);
	TestEqual(TEXT("no stop distance: montage as authored"), AWarriorEnemyCharacter::ComputeMeleeLungeScale(280.f, 0.f, 300.f), 1.f);
	TestEqual(TEXT("montage without root motion"), AWarriorEnemyCharacter::ComputeMeleeLungeScale(280.f, 130.f, 0.f), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEnemyFastSwingTest, "DungeonCrawler.Enemy.FastSwingCannotSkipTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEnemyFastSwingTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestEnemyCharacter* Enemy = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(FVector(200.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
	Enemy->GetAbilitySystemComponent()->InitAbilityActorInfo(Enemy, Enemy);

	// 적대 판정은 두 폰의 컨트롤러 팀 번호로 한다
	Enemy->Controller = Rig.World->SpawnActor<AWarriorAIController>();
	AAIController* HeroController = Rig.World->SpawnActor<AAIController>();
	HeroController->SetGenericTeamId(FGenericTeamId(0));
	Rig.Hero->Controller = HeroController;

	int32 Hits = 0;
	FGameplayEventMulticastDelegate& OnMeleeHit = Enemy->GetAbilitySystemComponent()->GenericGameplayEventCallbacks.FindOrAdd(WarriorGameplayTags::Shared_Event_MeleeHit);
	OnMeleeHit.AddLambda([&Hits](const FGameplayEventData*) { ++Hits; });

	UBoxComponent* Box = Enemy->GetRightHandCollisionBox();
	const FVector HeroLocation = Rig.Hero->GetActorLocation();
	Box->SetWorldLocation(HeroLocation + FVector(0.f, -200.f, 0.f));
	Enemy->GetEnemyCombatComponent()->ToggleWeaponCollision(true, EToggleDamageType::RightHand);
	Enemy->Tick(0.016f);

	// 한 프레임 만에 주인공 반대편으로 넘어가서, 어느 프레임에서도 상자가 주인공과 겹치지 않는다
	Box->SetWorldLocation(HeroLocation + FVector(0.f, 200.f, 0.f));
	TestEqual(TEXT("the overlap check alone misses"), Hits, 0);
	Enemy->Tick(0.016f);
	TestEqual(TEXT("the sweep between frames hits"), Hits, 1);
	Enemy->Tick(0.016f);
	TestEqual(TEXT("one hit per swing"), Hits, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEnemySwingWindowsTest, "DungeonCrawler.Enemy.CountsSwingWindows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEnemySwingWindowsTest::RunTest(const FString& Parameters)
{
	UAnimMontage* Montage = NewObject<UAnimMontage>();
	UClass* Window = UAnimNotifyState_DisableRootMotion::StaticClass();
	Montage->Notifies.AddDefaulted_GetRef().NotifyStateClass = NewObject<UAnimNotifyState>(Montage, Window);
	Montage->Notifies.AddDefaulted();
	Montage->Notifies.AddDefaulted_GetRef().NotifyStateClass = NewObject<UAnimNotifyState>(Montage, Window);
	TestEqual(TEXT("two windows, one plain notify"), AWarriorEnemyCharacter::CountSwingWindows(Montage, Window), 2);
	TestEqual(TEXT("no window class: nothing to split"), AWarriorEnemyCharacter::CountSwingWindows(Montage, nullptr), 0);
	TestEqual(TEXT("no montage playing"), AWarriorEnemyCharacter::CountSwingWindows(nullptr, Window), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
