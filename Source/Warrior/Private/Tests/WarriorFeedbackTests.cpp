#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CharacterFeedbackComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sound/SoundWave.h"
#include "Tests/WarriorTestEnemy.h"
#include "Tests/WarriorTestRig.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorFootPlantTest, "DungeonCrawler.Feedback.FootPlantsOncePerStep",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorFootPlantTest::RunTest(const FString& Parameters)
{
	bool bSwinging = false;
	TestFalse(TEXT("a foot already on the ground is silent"), UCharacterFeedbackComponent::AdvanceFoot(bSwinging, 0.f, 300.f));
	TestFalse(TEXT("lifting is silent"), UCharacterFeedbackComponent::AdvanceFoot(bSwinging, 600.f, 300.f));
	TestFalse(TEXT("slowing down is not a plant yet"), UCharacterFeedbackComponent::AdvanceFoot(bSwinging, 250.f, 300.f));
	TestTrue(TEXT("plants"), UCharacterFeedbackComponent::AdvanceFoot(bSwinging, 90.f, 300.f));
	TestFalse(TEXT("only once"), UCharacterFeedbackComponent::AdvanceFoot(bSwinging, 0.f, 300.f));
	TestFalse(TEXT("sliding on the planted foot is silent"), UCharacterFeedbackComponent::AdvanceFoot(bSwinging, 350.f, 300.f));
	TestFalse(TEXT("and does not count as a lift"), UCharacterFeedbackComponent::AdvanceFoot(bSwinging, 100.f, 300.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorUnseenStepTest, "DungeonCrawler.Feedback.UnseenEnemyStepsByDistance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorUnseenStepTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FHeroTestRig Rig;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorTestEnemyCharacter* Enemy = Rig.World->SpawnActor<AWarriorTestEnemyCharacter>(FVector(200.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
	Enemy->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	UCharacterFeedbackComponent* Feedback = Enemy->GetFeedbackComponent();
	Feedback->StepSound = NewObject<USoundWave>();
	Feedback->UnseenStride = 80.f;

	const auto Walk = [&](float Speed, EMovementMode Mode)
	{
		Feedback->StepsTaken = 0;
		Enemy->GetCharacterMovement()->SetMovementMode(Mode);
		Enemy->GetCharacterMovement()->Velocity = FVector(Speed, 0.f, 0.f);
		for (int32 Frame = 0; Frame < 20; ++Frame)
		{
			Feedback->TickComponent(0.05f, LEVELTICK_All, nullptr);
		}
		return Feedback->StepsTaken;
	};
	TestEqual(TEXT("300 cm in a second"), Walk(300.f, MOVE_Walking), 3);
	TestEqual(TEXT("standing"), Walk(0.f, MOVE_Walking), 0);
	TestEqual(TEXT("falling"), Walk(300.f, MOVE_Falling), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
