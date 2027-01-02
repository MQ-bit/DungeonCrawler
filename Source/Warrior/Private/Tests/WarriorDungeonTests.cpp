#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"
#include "Tests/WarriorTestEnemy.h"
#include "Dungeon/WarriorDungeonEnemySpawner.h"
#include "Dungeon/WarriorExtractionZone.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Controllers/WarriorAIController.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"

namespace
{
	/** 블랙보드만 있고 행동 트리는 없는 적의 컨트롤러 */
	AWarriorAIController* SpawnTestController(UWorld* World, APawn* Enemy)
	{
		// CreateWorld는 에디터 월드에만 AI 시스템을 만들어서, 없으면 블랙보드가 초기화되지 않는다
		World->CreateAISystem();
		AWarriorAIController* Controller = World->SpawnActor<AWarriorAIController>();
		Controller->SetPawn(Enemy);
		Enemy->Controller = Controller;
		UBlackboardData* Blackboard = NewObject<UBlackboardData>(GetTransientPackage());
		Blackboard->UpdatePersistentKey<UBlackboardKeyType_Object>(FName("TargetActor"));
		UBlackboardComponent* BlackboardComponent = nullptr;
		return Controller->UseBlackboard(Blackboard, BlackboardComponent) ? Controller : nullptr;
	}

	AWarriorDungeonEnemySpawner* SpawnTestSpawner(UWorld* World, EWarriorDungeonZone Zone)
	{
		AWarriorDungeonEnemySpawner* Spawner = World->SpawnActor<AWarriorDungeonEnemySpawner>(FVector(1000.f, 0.f, 0.f), FRotator::ZeroRotator);
		Spawner->Zone = Zone;
		FWarriorEnemyWaveSpawnerInfo& Info = Spawner->Enemies.AddDefaulted_GetRef();
		Info.SoftEnemyClassToSpawn = AWarriorTestEnemyCharacter::StaticClass();
		Info.MinPerSpawnCount = 2;
		Info.MaxPerSpawnCount = 3;
		return Spawner;
	}

	struct FKillRecord
	{
		int32 Count = 0;
		EWarriorDungeonZone Zone = EWarriorDungeonZone::Shallow;
		FVector Location = FVector::ZeroVector;
	};

	struct FExtractionTestRig : WarriorTests::FHeroTestRig
	{
		AWarriorExtractionZone* Zone = nullptr;
		int32 Completions = 0;

		FExtractionTestRig()
		{
			Hero->GetWarriorAbilitySystemComponent()->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 100.f);
			Zone = World->SpawnActor<AWarriorExtractionZone>(Hero->GetActorLocation(), FRotator::ZeroRotator);
			Zone->HoldSeconds = 3.f;
			Zone->OnExtractionCompleted.AddLambda([this]() { ++Completions; });
		}

		void SetHealth(float Value) const
		{
			Hero->GetWarriorAbilitySystemComponent()->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), Value);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEnemyCameraTest, "DungeonCrawler.Enemy.DoesNotPushCamera",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEnemyCameraTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	const AWarriorTestEnemyCharacter* Enemy = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>();
	TestEqual(TEXT("body lets the camera line through"), Enemy->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Camera), ECR_Ignore);
	TestEqual(TEXT("mesh lets the camera line through"), Enemy->GetMesh()->GetCollisionResponseToChannel(ECC_Camera), ECR_Ignore);
	const AWarriorHeroWeapon* Weapon = Rig.World->SpawnActor<AWarriorHeroWeapon>();
	TestEqual(TEXT("so does a weapon in hand"), Weapon->FindComponentByClass<UStaticMeshComponent>()->GetCollisionResponseToChannel(ECC_Camera), ECR_Ignore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorEnemyTargetAcquiredEventTest, "DungeonCrawler.Enemy.TargetAcquiredEventOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorEnemyTargetAcquiredEventTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestEnemyCharacter* Enemy = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
	AWarriorAIController* Controller = SpawnTestController(Rig.World, Enemy);
	if (!TestNotNull(TEXT("blackboard ready"), Controller))
	{
		return false;
	}

	int32 Events = 0;
	Enemy->GetAbilitySystemComponent()->GenericGameplayEventCallbacks.FindOrAdd(WarriorGameplayTags::Enemy_Event_TargetAcquired)
		.AddLambda([&Events](const FGameplayEventData*) { ++Events; });

	UAIPerceptionComponent* Perception = Controller->FindComponentByClass<UAIPerceptionComponent>();
	const UAISense& Sight = *GetDefault<UAISense_Sight>();
	const FVector HeroLocation = Rig.Hero->GetActorLocation();
	Perception->OnTargetPerceptionUpdated.Broadcast(Rig.Hero, FAIStimulus(Sight, 1.f, HeroLocation, Enemy->GetActorLocation(), FAIStimulus::SensingFailed));
	TestEqual(TEXT("no event while unseen"), Events, 0);

	Perception->OnTargetPerceptionUpdated.Broadcast(Rig.Hero, FAIStimulus(Sight, 1.f, HeroLocation, Enemy->GetActorLocation()));
	Perception->OnTargetPerceptionUpdated.Broadcast(Rig.Hero, FAIStimulus(Sight, 1.f, HeroLocation, Enemy->GetActorLocation()));
	TestEqual(TEXT("one event on first sight"), Events, 1);
	TestTrue(TEXT("hero targeted"), Controller->GetBlackboardComponent()->GetValueAsObject(FName("TargetActor")) == Rig.Hero);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorSpawnerSpawnsWithinRangeTest, "DungeonCrawler.Spawner.SpawnsWithinRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorSpawnerSpawnsWithinRangeTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	AWarriorDungeonEnemySpawner* Spawner = SpawnTestSpawner(Rig.World, EWarriorDungeonZone::Shallow);

	for (int32 Round = 0; Round < 5; ++Round)
	{
		const int32 Spawned = Spawner->SpawnEnemies().Num();
		TestTrue(FString::Printf(TEXT("round %d spawned %d, expected 2..3"), Round, Spawned), Spawned >= 2 && Spawned <= 3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorSpawnerKilledEnemyReportsZoneTest, "DungeonCrawler.Spawner.KilledEnemyReportsZone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorSpawnerKilledEnemyReportsZoneTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	AWarriorDungeonEnemySpawner* Spawner = SpawnTestSpawner(Rig.World, EWarriorDungeonZone::Deep);
	FKillRecord Record;
	Spawner->OnEnemyKilled.AddLambda([&Record](AActor*, EWarriorDungeonZone Zone, const FVector& Location)
	{
		++Record.Count;
		Record.Zone = Zone;
		Record.Location = Location;
	});

	const TArray<AWarriorEnemyCharacter*> Enemies = Spawner->SpawnEnemies();
	if (!TestTrue(TEXT("spawned"), Enemies.Num() > 0))
	{
		return false;
	}
	const FVector KilledAt = Enemies[0]->GetActorLocation();
	Enemies[0]->Destroy();

	TestEqual(TEXT("reported once"), Record.Count, 1);
	TestEqual(TEXT("zone"), Record.Zone, EWarriorDungeonZone::Deep);
	TestEqual(TEXT("location"), Record.Location, KilledAt);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorSpawnerTeardownDoesNotReportTest, "DungeonCrawler.Spawner.TeardownDoesNotReport",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorSpawnerTeardownDoesNotReportTest::RunTest(const FString& Parameters)
{
	WarriorTests::FHeroTestRig Rig;
	AWarriorDungeonEnemySpawner* Spawner = SpawnTestSpawner(Rig.World, EWarriorDungeonZone::Shallow);
	int32 Reports = 0;
	Spawner->OnEnemyKilled.AddLambda([&Reports](AActor*, EWarriorDungeonZone, const FVector&) { ++Reports; });
	const TArray<AWarriorEnemyCharacter*> Enemies = Spawner->SpawnEnemies();
	if (!TestTrue(TEXT("spawned"), Enemies.Num() > 0))
	{
		return false;
	}

	Rig.World->bIsTearingDown = true;
	Enemies[0]->Destroy();
	Rig.World->bIsTearingDown = false;

	TestEqual(TEXT("no report while tearing down"), Reports, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExtractionHoldCompletesTest, "DungeonCrawler.Extraction.HoldCompletes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExtractionHoldCompletesTest::RunTest(const FString& Parameters)
{
	FExtractionTestRig Rig;
	Rig.Zone->SetZoneActive(true);

	Rig.Zone->AdvanceHold(1.01f);
	Rig.Zone->AdvanceHold(1.01f);
	TestEqual(TEXT("not yet"), Rig.Completions, 0);
	TestTrue(TEXT("progress shown"), Rig.Zone->GetProgress() > 0.6f);
	Rig.Zone->AdvanceHold(1.01f);
	TestEqual(TEXT("completed once"), Rig.Completions, 1);

	Rig.Zone->AdvanceHold(5.f);
	TestEqual(TEXT("not again"), Rig.Completions, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExtractionDamageResetsTest, "DungeonCrawler.Extraction.DamageResetsHold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExtractionDamageResetsTest::RunTest(const FString& Parameters)
{
	FExtractionTestRig Rig;
	Rig.Zone->SetZoneActive(true);

	Rig.Zone->AdvanceHold(2.f);
	Rig.SetHealth(90.f);
	TestEqual(TEXT("progress reset by damage"), Rig.Zone->GetProgress(), 0.f);

	Rig.Zone->AdvanceHold(1.5f);
	TestEqual(TEXT("not completed"), Rig.Completions, 0);

	Rig.SetHealth(95.f);
	TestTrue(TEXT("healing does not reset"), Rig.Zone->GetProgress() > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExtractionLeavingResetsTest, "DungeonCrawler.Extraction.LeavingResetsHold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExtractionLeavingResetsTest::RunTest(const FString& Parameters)
{
	FExtractionTestRig Rig;
	Rig.Zone->SetZoneActive(true);

	Rig.Zone->AdvanceHold(2.f);
	Rig.Hero->SetActorLocation(Rig.Zone->GetActorLocation() + FVector(500.f, 0.f, 0.f));
	Rig.Zone->AdvanceHold(0.1f);

	TestEqual(TEXT("progress reset outside"), Rig.Zone->GetProgress(), 0.f);
	TestEqual(TEXT("not completed"), Rig.Completions, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExtractionAlertTest, "DungeonCrawler.Extraction.HoldAlertsNearbyEnemies",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExtractionAlertTest::RunTest(const FString& Parameters)
{
	FExtractionTestRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const auto SpawnController = [&](float Distance)
	{
		return SpawnTestController(Rig.World, Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(Rig.Zone->GetActorLocation() + FVector(Distance, 0.f, 0.f), FRotator::ZeroRotator, Params));
	};
	const AWarriorAIController* Near = SpawnController(Rig.Zone->AlertRadius - 100.f);
	const AWarriorAIController* Far = SpawnController(Rig.Zone->AlertRadius + 100.f);
	if (!TestTrue(TEXT("blackboards ready"), Near && Far))
	{
		return false;
	}
	const auto GetTarget = [](const AWarriorAIController* Controller) { return Controller->GetBlackboardComponent()->GetValueAsObject(FName("TargetActor")); };

	Rig.Zone->AdvanceHold(0.1f);
	TestNull(TEXT("an inactive exit wakes nobody"), GetTarget(Near));

	Rig.Zone->SetZoneActive(true);
	Rig.Zone->AdvanceHold(0.1f);
	TestTrue(TEXT("enemy in the room hunts the hero"), GetTarget(Near) == Rig.Hero);
	TestNull(TEXT("enemy far away stays asleep"), GetTarget(Far));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorExtractionInactiveTest, "DungeonCrawler.Extraction.InactiveDoesNothing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorExtractionInactiveTest::RunTest(const FString& Parameters)
{
	FExtractionTestRig Rig;

	Rig.Zone->AdvanceHold(5.f);

	TestEqual(TEXT("no progress"), Rig.Zone->GetProgress(), 0.f);
	TestEqual(TEXT("not completed"), Rig.Completions, 0);
	return true;
}

#endif
