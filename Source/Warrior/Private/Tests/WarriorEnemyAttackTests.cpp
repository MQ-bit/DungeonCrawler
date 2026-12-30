#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifies/AnimNotifyState_DisableRootMotion.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/Combat/EnemyCombatComponent.h"
#include "Components/StaticMeshComponent.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorFastWeaponSwingTest, "DungeonCrawler.Combat.FastWeaponSwingFollowsTheArc",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorFastWeaponSwingTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestEnemyCharacter* Enemy = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(Rig.Hero->GetActorLocation() + FVector(200.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
	Enemy->Controller = Rig.World->SpawnActor<AWarriorAIController>();
	AAIController* HeroController = Rig.World->SpawnActor<AAIController>();
	HeroController->SetGenericTeamId(FGenericTeamId(0));
	Rig.Hero->Controller = HeroController;
	Rig.Hero->GetAbilitySystemComponent()->InitAbilityActorInfo(Rig.Hero, Rig.Hero);

	int32 Hits = 0;
	Rig.Hero->GetAbilitySystemComponent()->GenericGameplayEventCallbacks.FindOrAdd(WarriorGameplayTags::Shared_Event_MeleeHit).AddLambda([&Hits](const FGameplayEventData*) { ++Hits; });

	Params.Instigator = Rig.Hero;
	AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>(Params);
	Rig.Combat()->RegisterSpawnedWeapon(WarriorGameplayTags::Player_Weapon_Axe, Weapon, true);
	const auto PlaceAt = [&](float Degrees) { Weapon->SetActorLocation(Rig.Hero->GetActorLocation() + FRotator(0.f, Degrees, 0.f).RotateVector(FVector(200.f, 0.f, 0.f))); };

	// 60도 옆에서 반대쪽 60도로 한 프레임에 넘어간다. 두 자리를 잇는 직선은 적보다 100cm 안쪽을 지난다
	PlaceAt(-60.f);
	Rig.Combat()->ToggleWeaponCollision(true);
	TestTrue(TEXT("ticks during the swing"), Weapon->IsActorTickEnabled());
	Weapon->Tick(0.016f);
	PlaceAt(60.f);
	TestEqual(TEXT("neither end touches the enemy"), Hits, 0);
	Weapon->Tick(0.016f);
	TestEqual(TEXT("the arc between frames hits"), Hits, 1);
	PlaceAt(-60.f);
	Weapon->Tick(0.016f);
	TestEqual(TEXT("one hit per swing"), Hits, 1);

	Rig.Combat()->ToggleWeaponCollision(false);
	TestFalse(TEXT("stops ticking after the swing"), Weapon->IsActorTickEnabled());
	Rig.Combat()->ToggleWeaponCollision(true);
	Weapon->Tick(0.016f);
	TestEqual(TEXT("the next swing does not reach back to where the last one ended"), Hits, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorShieldStrikeTest, "DungeonCrawler.Combat.ShieldStrikeHitsWithTheShield",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorShieldStrikeTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestEnemyCharacter* Enemy = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(FVector(400.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
	Enemy->Controller = Rig.World->SpawnActor<AWarriorAIController>();
	AAIController* HeroController = Rig.World->SpawnActor<AAIController>();
	HeroController->SetGenericTeamId(FGenericTeamId(0));
	Rig.Hero->Controller = HeroController;
	Rig.Hero->GetAbilitySystemComponent()->InitAbilityActorInfo(Rig.Hero, Rig.Hero);

	int32 Hits = 0;
	Rig.Hero->GetAbilitySystemComponent()->GenericGameplayEventCallbacks.FindOrAdd(WarriorGameplayTags::Shared_Event_MeleeHit).AddLambda([&Hits](const FGameplayEventData*) { ++Hits; });

	UBoxComponent* Box = Rig.Hero->GetShieldCollisionBox();
	// 시험 월드의 배우는 플레이를 시작하지 않아 엔진이 겹침을 계산하지 않으므로 닿은 것을 직접 알린다
	const auto Touch = [&]() { Box->OnComponentBeginOverlap.Broadcast(Box, Enemy, Enemy->GetCapsuleComponent(), 0, false, FHitResult()); };
	const auto Toggle = [&](bool bEnable) { Rig.Combat()->ToggleWeaponCollision(bEnable, EToggleDamageType::LeftHand); };

	Toggle(true);
	TestFalse(TEXT("no shield worn: nothing to hit with"), Box->IsQueryCollisionEnabled());

	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Rig.Hero->GetShieldMesh()->SetStaticMesh(Mesh);
	Toggle(true);
	TestTrue(TEXT("on during the swing"), Box->IsQueryCollisionEnabled());
	TestEqual(TEXT("as big as the worn shield"), Box->GetUnscaledBoxExtent(), FVector(Mesh->GetBounds().BoxExtent));
	Touch();
	Touch();
	TestEqual(TEXT("one hit per swing"), Hits, 1);
	Toggle(false);
	TestFalse(TEXT("off after the swing"), Box->IsQueryCollisionEnabled());
	Toggle(true);
	Touch();
	TestEqual(TEXT("the next swing hits again"), Hits, 2);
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
