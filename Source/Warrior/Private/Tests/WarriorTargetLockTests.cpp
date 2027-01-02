#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/Abilities/HeroGameplayAbility_TargetLock.h"
#include "AbilitySystem/WarriorTargetLockRules.h"
#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"
#include "WarriorFunctionLibrary.h"

namespace
{
	/** 주인공이 원점에 있고 카메라는 2m 뒤에서 +X를 본다 */
	struct FTargetLockRig : WarriorTests::FHeroTestRig
	{
		WarriorTargetLockRules::FView View;

		FTargetLockRig()
		{
			View = { Hero, FVector(-200.f, 0.f, 60.f), 0.f };
		}

		/** 주인공에서 Degrees도(오른쪽이 +) 돌아간 쪽 Distance cm에 적을 세운다 */
		AWarriorTestEnemyCharacter* SpawnEnemy(float Degrees, float Distance) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AWarriorTestEnemyCharacter* Enemy = World->SpawnActor<AWarriorTestEnemyCharacter>(FRotator(0.f, Degrees, 0.f).Vector() * Distance, FRotator::ZeroRotator, Params);
			Enemy->GetAbilitySystemComponent()->InitAbilityActorInfo(Enemy, Enemy);
			return Enemy;
		}

		void SpawnWall(float X) const
		{
			AActor* Wall = World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
			Box->SetBoxExtent(FVector(10.f, 300.f, 300.f));
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Wall->SetRootComponent(Box);
			Box->RegisterComponent();
			Wall->SetActorLocation(FVector(X, 0.f, 0.f));
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorTargetLockPickTest, "DungeonCrawler.TargetLock.PicksWhatTheCameraLooksAt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorTargetLockPickTest::RunTest(const FString& Parameters)
{
	const FTargetLockRig Rig;
	Rig.SpawnEnemy(180.f, 500.f);
	TestNull(TEXT("an enemy behind the camera is not picked"), WarriorTargetLockRules::FindTarget(Rig.View));
	Rig.SpawnEnemy(0.f, WarriorTargetLockRules::PickDistance + 100.f);
	TestNull(TEXT("an enemy out of range is not picked"), WarriorTargetLockRules::FindTarget(Rig.View));

	AWarriorEnemyCharacter* Side = Rig.SpawnEnemy(50.f, 500.f);
	TestEqual(TEXT("alone at the side"), WarriorTargetLockRules::FindTarget(Rig.View), Side);
	AWarriorEnemyCharacter* Front = Rig.SpawnEnemy(0.f, 800.f);
	TestEqual(TEXT("the one in the middle beats the nearer one at the side"), WarriorTargetLockRules::FindTarget(Rig.View), Front);
	AWarriorEnemyCharacter* Near = Rig.SpawnEnemy(3.f, 300.f);
	TestEqual(TEXT("in the same direction the nearer one wins"), WarriorTargetLockRules::FindTarget(Rig.View), Near);

	UWarriorFunctionLibrary::AddGameplayTagToActorIfNone(Near, WarriorGameplayTags::Shared_Status_Dead);
	TestEqual(TEXT("the dead are skipped"), WarriorTargetLockRules::FindTarget(Rig.View), Front);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorTargetLockWallTest, "DungeonCrawler.TargetLock.WallHidesTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorTargetLockWallTest::RunTest(const FString& Parameters)
{
	const FTargetLockRig Rig;
	AWarriorEnemyCharacter* Enemy = Rig.SpawnEnemy(0.f, 500.f);
	TestEqual(TEXT("in the open"), WarriorTargetLockRules::FindTarget(Rig.View), Enemy);
	AWarriorEnemyCharacter* Between = Rig.SpawnEnemy(0.f, 250.f);
	TestTrue(TEXT("another enemy in between does not hide it"), Rig.View.CanSee(*Enemy));
	Rig.SpawnWall(300.f);
	TestFalse(TEXT("the wall blocks the view"), Rig.View.CanSee(*Enemy));
	Between->Destroy();
	TestNull(TEXT("behind a wall"), WarriorTargetLockRules::FindTarget(Rig.View));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorTargetLockSwitchTest, "DungeonCrawler.TargetLock.SwitchesToTheNextOnScreen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorTargetLockSwitchTest::RunTest(const FString& Parameters)
{
	const FTargetLockRig Rig;
	const AWarriorEnemyCharacter* Middle = Rig.SpawnEnemy(0.f, 500.f);
	AWarriorEnemyCharacter* NextRight = Rig.SpawnEnemy(20.f, 900.f);
	AWarriorEnemyCharacter* FarRight = Rig.SpawnEnemy(55.f, 400.f);
	TestEqual(TEXT("right goes to the neighbour, not the nearest"), WarriorTargetLockRules::FindNextTarget(Rig.View, *Middle, true), NextRight);
	TestEqual(TEXT("right again"), WarriorTargetLockRules::FindNextTarget(Rig.View, *NextRight, true), FarRight);
	TestNull(TEXT("nobody on the left"), WarriorTargetLockRules::FindNextTarget(Rig.View, *Middle, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorTargetLockFlickTest, "DungeonCrawler.TargetLock.OnlyAFlickSwitches",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorTargetLockFlickTest::RunTest(const FString& Parameters)
{
	for (const float FramesPerSecond : { 30.f, 144.f })
	{
		const auto CountSwitches = [FramesPerSecond](float UnitsPerSecond, float Seconds)
		{
			WarriorTargetLockRules::FFlick Flick;
			int32 Count = 0;
			for (int32 Frame = 0; Frame < FMath::RoundToInt(Seconds * FramesPerSecond); ++Frame)
			{
				Count += Flick.Add(UnitsPerSecond / FramesPerSecond, 10.0 + Frame / FramesPerSecond);
			}
			return Count;
		};
		TestEqual(FString::Printf(TEXT("slow drift at %.0f fps"), FramesPerSecond), CountSwitches(40.f, 3.f), 0);
		TestEqual(FString::Printf(TEXT("flick right at %.0f fps"), FramesPerSecond), CountSwitches(200.f, 0.15f), 1);
		TestEqual(FString::Printf(TEXT("a long swipe left counts once at %.0f fps"), FramesPerSecond), CountSwitches(-200.f, 1.f), -1);
	}

	WarriorTargetLockRules::FFlick Flick;
	TestEqual(TEXT("first flick"), Flick.Add(20.f, 1.0), 1);
	TestEqual(TEXT("the hand coming back does not switch back"), Flick.Add(-40.f, 1.05), 0);
	TestEqual(TEXT("after a pause it counts again"), Flick.Add(-20.f, 1.5), -1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorTargetLockNoTargetTest, "DungeonCrawler.TargetLock.PressingWithNobodyAroundChangesNothing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorTargetLockNoTargetTest::RunTest(const FString& Parameters)
{
	const FTargetLockRig Rig;
	UAbilitySystemComponent* ASC = Rig.Hero->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(Rig.Hero, Rig.Hero);
	const float SpeedBefore = Rig.Hero->GetCharacterMovement()->MaxWalkSpeed;
	const FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(FGameplayAbilitySpec(UHeroGameplayAbility_TargetLock::StaticClass()));
	ASC->TryActivateAbility(Handle);
	TestFalse(TEXT("the lock does not stay on"), ASC->FindAbilitySpecFromHandle(Handle)->IsActive());
	TestEqual(TEXT("walk speed"), Rig.Hero->GetCharacterMovement()->MaxWalkSpeed, SpeedBefore);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
