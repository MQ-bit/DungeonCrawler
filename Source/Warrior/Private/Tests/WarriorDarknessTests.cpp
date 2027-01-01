#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/WarriorTestRig.h"
#include "Dungeon/WarriorDarkness.h"
#include "Dungeon/WarriorDungeonLayout.h"

namespace
{
	const FVector TestExitInRoom(-800.f, -1200.f, 100.f);
	const FVector TestRoomCenter(-800.f, -800.f, 100.f);

	FVector GetDeepestExit(const FWarriorDungeonLayout& Layout)
	{
		return Layout.Pieces.FindByPredicate([](const FWarriorDungeonPlacement& Piece) { return Piece.Role == EWarriorDungeonRole::Deepest; })
			->GetTransform()
			.TransformPosition(TestExitInRoom);
	}

	bool IsFloor(const FWarriorDungeonLayout& Layout, const FVector& At)
	{
		return Layout.Pieces.ContainsByPredicate([&At](const FWarriorDungeonPlacement& Piece)
		{
			const FIntRect Rect = Piece.GetRect() * WarriorDungeonLayout::CellSize;
			return At.X >= Rect.Min.X && At.X < Rect.Max.X && At.Y >= Rect.Min.Y && At.Y < Rect.Max.Y;
		});
	}

	FVector Slide(const FWarriorDungeonLayout& Layout, const FVector& At, const FVector& Move)
	{
		for (const FVector& Mask : { FVector(1.f, 1.f, 0.f), FVector(1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f) })
		{
			if (const FVector To = At + Move * Mask; To != At && IsFloor(Layout, To))
			{
				return To;
			}
		}
		return At;
	}

	struct FDarknessTestRig : WarriorTests::FHeroTestRig
	{
		FWarriorDungeonLayout Layout = *WarriorDungeonLayout::Generate(1);
		AWarriorDarkness* Darkness = nullptr;

		FDarknessTestRig()
		{
			SetBase(UWarriorAttributeSet::GetMaxHealthAttribute(), 200.f);
			SetBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 200.f);
			SetBase(UWarriorAttributeSet::GetDefensePowerAttribute(), 1000.f);
			Darkness = World->SpawnActor<AWarriorDarkness>();
			Darkness->Init(Layout, GetDeepestExit(Layout));
			Darkness->Begin();
		}

		void SetBase(const FGameplayAttribute& Attribute, float Value) const { Hero->GetWarriorAbilitySystemComponent()->SetNumericAttributeBase(Attribute, Value); }
		float GetHealth() const { return Hero->GetWarriorAbilitySystemComponent()->GetNumericAttribute(UWarriorAttributeSet::GetCurrentHealthAttribute()); }
		void PutHeroInEntrance() const { Hero->SetActorLocation(Layout.Pieces[0].GetTransform().TransformPosition(TestRoomCenter)); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDarknessDistanceTest, "DungeonCrawler.Darkness.WayInAlwaysLeadsToTheExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDarknessDistanceTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		const FWarriorDungeonLayout Layout = *WarriorDungeonLayout::Generate(Seed);
		const FVector Exit = GetDeepestExit(Layout);
		const FWarriorDungeonDistance Distance(Layout, Exit);
		TestTrue(FString::Printf(TEXT("seed %d: exit is the goal"), Seed), Distance.GetMeters(Exit) == 0.f);

		for (const FWarriorDungeonPlacement& Piece : Layout.Pieces)
		{
			const FIntRect Rect = Piece.GetRect();
			FVector At(FVector2D(Rect.Min + Rect.Max) * WarriorDungeonLayout::CellSize / 2.f, 0.f);
			const float Start = Distance.GetMeters(At);
			// 한 걸음에 50cm씩 안내를 따라가고 벽에서는 미끄러진다. 막히거나 맴돌면 걸음이 모자란다.
			int32 Steps = FMath::CeilToInt32(Start * 2.5f) + 10;
			while (Distance.GetMeters(At) > 2.f && Steps-- > 0)
			{
				At = Slide(Layout, At, FVector(Distance.GetWayIn(At), 0.f) * 50.f);
			}
			if (Steps <= 0)
			{
				AddError(FString::Printf(TEXT("seed %d: lost on the way from a piece %.0fm away, stopped at %s"), Seed, Start, *At.ToCompactString()));
			}
		}

		const float Entrance = Distance.GetMeters(Layout.Pieces[0].GetTransform().TransformPosition(TestRoomCenter));
		if (Entrance < Distance.GetFarthestMeters() * 0.75f)
		{
			AddError(FString::Printf(TEXT("seed %d: the entrance (%.0fm of %.0fm) outlives the first stage"), Seed, Entrance, Distance.GetFarthestMeters()));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDarknessScheduleTest, "DungeonCrawler.Darkness.WaitsThenAdvancesInStages",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDarknessScheduleTest::RunTest(const FString& Parameters)
{
	FDarknessTestRig Rig;
	Rig.Hero->SetActorLocation(GetDeepestExit(Rig.Layout));
	const float Farthest = FWarriorDungeonDistance(Rig.Layout, GetDeepestExit(Rig.Layout)).GetFarthestMeters();

	TestTrue(TEXT("nothing is dark at the start"), Rig.Darkness->GetState().SafeMeters > Farthest);
	TestEqual(TEXT("first wait"), Rig.Darkness->GetState().SecondsLeft, 150.f);
	Rig.Darkness->Advance(150.f);
	TestTrue(TEXT("advancing"), Rig.Darkness->GetState().bAdvancing);
	Rig.Darkness->Advance(60.f);
	TestFalse(TEXT("waiting again"), Rig.Darkness->GetState().bAdvancing);
	TestEqual(TEXT("a quarter is gone"), Rig.Darkness->GetState().SafeMeters, Farthest * 0.75f, 0.01f);
	TestEqual(TEXT("second stage hurts more"), Rig.Darkness->GetState().DamagePercent, 3.f);
	Rig.Darkness->Advance(270.f);
	TestTrue(TEXT("finished"), Rig.Darkness->GetState().bFinished);
	TestEqual(TEXT("the deepest exit stays"), Rig.Darkness->GetState().SafeMeters, Rig.Darkness->MinSafeMeters);
	TestEqual(TEXT("no damage at the deepest exit"), Rig.GetHealth(), 200.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDarknessDamageTest, "DungeonCrawler.Darkness.HurtsEverySecondInside",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDarknessDamageTest::RunTest(const FString& Parameters)
{
	FDarknessTestRig Rig;
	Rig.PutHeroInEntrance();
	Rig.Darkness->Advance(150.f);
	TestEqual(TEXT("safe before it moves"), Rig.GetHealth(), 200.f);

	Rig.Darkness->Advance(60.f);
	TestEqual(TEXT("a long frame hurts once, armour does not help"), Rig.GetHealth(), 194.f);
	Rig.Darkness->Advance(0.5f);
	TestEqual(TEXT("not yet a second"), Rig.GetHealth(), 194.f);
	Rig.Darkness->Advance(0.5f);
	TestEqual(TEXT("every second"), Rig.GetHealth(), 188.f);

	Rig.Darkness->Stop();
	Rig.Darkness->Advance(5.f);
	TestEqual(TEXT("no damage after the run"), Rig.GetHealth(), 188.f);

	Rig.Darkness->Begin();
	Rig.SetBase(UWarriorAttributeSet::GetCurrentHealthAttribute(), 1.f);
	Rig.Darkness->Advance(210.f);
	TestTrue(TEXT("it can kill"), Rig.Hero->GetWarriorAbilitySystemComponent()->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead));
	return true;
}

#endif
