#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/Count.h"
#include "Dungeon/WarriorDungeonLayout.h"

namespace
{
	constexpr int32 SweepSeedCount = 1000;

	FString Describe(const FWarriorDungeonLayout& Layout)
	{
		FString Text;
		for (const FWarriorDungeonPlacement& Piece : Layout.Pieces)
		{
			Text += FString::Printf(TEXT("%d:%d,%d:%d:%d;"), static_cast<int32>(Piece.Piece), Piece.Origin.X, Piece.Origin.Y, Piece.Turns, Piece.Variant);
		}
		return Text;
	}

	/** 생성기의 겹침 검사를 쓰지 않고 칸을 하나씩 칠해 본다. */
	bool HasOverlap(const FWarriorDungeonLayout& Layout)
	{
		TSet<FIntPoint> Filled;
		for (const FWarriorDungeonPlacement& Piece : Layout.Pieces)
		{
			const FIntRect Rect = Piece.GetRect();
			for (int32 X = Rect.Min.X; X < Rect.Max.X; ++X)
			{
				for (int32 Y = Rect.Min.Y; Y < Rect.Max.Y; ++Y)
				{
					bool bAlreadyFilled = false;
					Filled.Add(FIntPoint(X, Y), &bAlreadyFilled);
					if (bAlreadyFilled)
					{
						return true;
					}
				}
			}
		}
		return false;
	}

	/** 마주 보는 문이 없고 막지도 않은 문의 수. 있으면 던전 바깥이 보인다. */
	int32 CountOpenDoors(const FWarriorDungeonLayout& Layout)
	{
		TArray<FWarriorDungeonDoor> Doors;
		for (const FWarriorDungeonPlacement& Piece : Layout.Pieces)
		{
			for (int32 Index = 0; Index < WarriorDungeonLayout::GetDoors(Piece.Piece).Num(); ++Index)
			{
				Doors.Add(Piece.GetDoor(Index));
			}
		}
		return Algo::CountIf(Doors, [&](const FWarriorDungeonDoor& Door)
		{
			const int32 Facing = Algo::CountIf(Doors, [&Door](const FWarriorDungeonDoor& Other) { return Other.Position == Door.Position && Other.Direction == Door.Direction * -1; });
			const int32 Closed = Algo::CountIf(Layout.ClosedDoors, [&Door](const FWarriorDungeonDoor& Other) { return Other.Position == Door.Position && Other.Direction == Door.Direction; });
			return Facing + Closed != 1;
		});
	}

	/** 막은 문 뒤에는 검은 판이 서므로 그 자리에 다른 조각이 붙으면 안 된다. */
	bool IsPieceBehindClosedDoor(const FWarriorDungeonLayout& Layout)
	{
		return Layout.ClosedDoors.ContainsByPredicate([&Layout](const FWarriorDungeonDoor& Door)
		{
			const FIntPoint Along(FMath::Abs(Door.Direction.Y), FMath::Abs(Door.Direction.X));
			const FIntPoint First = Door.Position - Along;
			const FIntPoint Second = Door.Position + Along + Door.Direction;
			const FIntRect Behind(First.ComponentMin(Second), First.ComponentMax(Second));
			return Layout.Pieces.ContainsByPredicate([&Behind](const FWarriorDungeonPlacement& Piece)
			{
				const FIntRect Rect = Piece.GetRect();
				return Rect.Min.X < Behind.Max.X && Behind.Min.X < Rect.Max.X && Rect.Min.Y < Behind.Max.Y && Behind.Min.Y < Rect.Max.Y;
			});
		});
	}

	int32 CountRole(const FWarriorDungeonLayout& Layout, EWarriorDungeonRole Role)
	{
		return Algo::CountIf(Layout.Pieces, [Role](const FWarriorDungeonPlacement& Piece) { return Piece.Role == Role; });
	}

	const TCHAR* FindProblem(const FWarriorDungeonLayout& Layout)
	{
		if (HasOverlap(Layout))
		{
			return TEXT("pieces overlap");
		}
		if (CountOpenDoors(Layout) > 0)
		{
			return TEXT("a door leads outside");
		}
		if (IsPieceBehindClosedDoor(Layout))
		{
			return TEXT("a piece stands behind a closed door");
		}
		for (const EWarriorDungeonRole Role : { EWarriorDungeonRole::Entrance, EWarriorDungeonRole::GiantHall, EWarriorDungeonRole::Deepest })
		{
			if (CountRole(Layout, Role) != 1)
			{
				return TEXT("a required room is missing");
			}
		}
		if (!FMath::IsWithinInclusive(CountRole(Layout, EWarriorDungeonRole::Hall), 2, 3))
		{
			return TEXT("wrong number of halls");
		}
		if (!FMath::IsWithinInclusive(CountRole(Layout, EWarriorDungeonRole::SideRoom), 2, 3))
		{
			return TEXT("wrong number of side rooms");
		}
		if (!FMath::IsWithinInclusive(CountRole(Layout, EWarriorDungeonRole::SmallRoom), 1, 2))
		{
			return TEXT("wrong number of small rooms");
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDungeonLayoutSweepTest, "DungeonCrawler.DungeonLayout.ThousandSeedsAreValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDungeonLayoutSweepTest::RunTest(const FString& Parameters)
{
	TSet<FString> Distinct;
	int32 FewestPieces = MAX_int32;
	int32 MostPieces = 0;
	int32 Turned = 0;

	for (int32 Seed = 1; Seed <= SweepSeedCount; ++Seed)
	{
		const TOptional<FWarriorDungeonLayout> Layout = WarriorDungeonLayout::Generate(Seed);
		if (!Layout)
		{
			AddError(FString::Printf(TEXT("seed %d: no layout"), Seed));
			continue;
		}
		const TCHAR* Problem = FindProblem(*Layout);
		if (Problem)
		{
			AddError(FString::Printf(TEXT("seed %d: %s"), Seed, Problem));
		}

		Distinct.Add(Describe(*Layout));
		FewestPieces = FMath::Min(FewestPieces, Layout->Pieces.Num());
		MostPieces = FMath::Max(MostPieces, Layout->Pieces.Num());
		Turned += Layout->Pieces.Last().Turns != 1 ? 1 : 0;
	}

	AddInfo(FString::Printf(TEXT("distinct %d, pieces %d to %d, last room turned in %d"), Distinct.Num(), FewestPieces, MostPieces, Turned));
	TestEqual(TEXT("every seed gives its own dungeon"), Distinct.Num(), SweepSeedCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDungeonLayoutSameSeedTest, "DungeonCrawler.DungeonLayout.SameSeedSameDungeon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDungeonLayoutSameSeedTest::RunTest(const FString& Parameters)
{
	for (const int32 Seed : { 1, 77, 123456, MAX_int32 })
	{
		const TOptional<FWarriorDungeonLayout> First = WarriorDungeonLayout::Generate(Seed);
		const TOptional<FWarriorDungeonLayout> Second = WarriorDungeonLayout::Generate(Seed);
		if (TestTrue(TEXT("both are built"), First.IsSet() && Second.IsSet()))
		{
			TestEqual(FString::Printf(TEXT("seed %d repeats"), Seed), Describe(*First), Describe(*Second));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDungeonLayoutMiddleRoomTest, "DungeonCrawler.DungeonLayout.RareEnemyStaysInTheMiddleZone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDungeonLayoutMiddleRoomTest::RunTest(const FString& Parameters)
{
	int32 Picked = 0;
	int32 WrongRooms = 0;
	int32 Missing = 0;
	for (int32 Seed = 1; Seed <= SweepSeedCount; ++Seed)
	{
		const TOptional<FWarriorDungeonLayout> Layout = WarriorDungeonLayout::Generate(Seed);
		if (!Layout)
		{
			continue;
		}
		const int32 Room = WarriorDungeonLayout::PickMiddleRoom(*Layout, Seed, 0.5f);
		if (Room != INDEX_NONE)
		{
			++Picked;
			const FWarriorDungeonPlacement& Piece = Layout->Pieces[Room];
			const bool bFightRoom = Piece.Role == EWarriorDungeonRole::Hall || Piece.Role == EWarriorDungeonRole::SideRoom;
			WrongRooms += Piece.Zone != EWarriorDungeonZone::Middle || !bFightRoom ? 1 : 0;
		}
		Missing += WarriorDungeonLayout::PickMiddleRoom(*Layout, Seed, 1.f) == INDEX_NONE ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("picked in %d, no middle room in %d"), Picked, Missing));
	TestEqual(TEXT("always a fighting room of the middle zone"), WrongRooms, 0);
	TestEqual(TEXT("every dungeon has such a room"), Missing, 0);
	TestTrue(TEXT("about half of the dungeons"), FMath::Abs(Picked - SweepSeedCount / 2) < SweepSeedCount / 20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorDungeonLayoutEntranceTest, "DungeonCrawler.DungeonLayout.EntranceStaysAtPlayerStart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorDungeonLayoutEntranceTest::RunTest(const FString& Parameters)
{
	const TOptional<FWarriorDungeonLayout> Layout = WarriorDungeonLayout::Generate(1);
	if (TestTrue(TEXT("built"), Layout.IsSet()))
	{
		// 맵의 PlayerStart는 (-500, 400)에 고정돼 있다
		const FIntRect Rect = Layout->Pieces[0].GetRect() * WarriorDungeonLayout::CellSize;
		TestTrue(TEXT("player start is inside the entrance room"), Rect.Contains(FIntPoint(-500, 400)));
		TestEqual(TEXT("door faces the first passage"), Layout->Pieces[0].GetDoor(0).Direction, FIntPoint(1, 0));
	}
	return true;
}

#endif
