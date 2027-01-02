#include "Dungeon/WarriorDungeonLayout.h"
#include "Math/RandomStream.h"

namespace
{
	constexpr int32 MaxLayoutAttempts = 200;
	constexpr int32 MaxLinkAttempts = 12;

	struct FPieceShape
	{
		FIntRect Rect;
		TArray<FWarriorDungeonDoor> Doors;
	};

	/** 팩 블루프린트의 로컬 좌표 그대로다. 잰 값은 docs/specs/2027-01-01-random-dungeon-design.md에 있다. */
	const FPieceShape& GetShape(EWarriorDungeonPiece Piece)
	{
		static const FIntPoint Back(0, -1), Front(0, 1), Right(1, 0), Left(-1, 0);
		static const TMap<EWarriorDungeonPiece, FPieceShape> Shapes = {
			{ EWarriorDungeonPiece::Room, { FIntRect(-4, -4, 0, 0), { { { -2, 0 }, Front } } } },
			{ EWarriorDungeonPiece::Hall, { FIntRect(0, 0, 4, 8), { { { 2, 0 }, Back }, { { 2, 8 }, Front } } } },
			{ EWarriorDungeonPiece::Fork, { FIntRect(0, -2, 2, 0), { { { 1, -2 }, Back }, { { 1, 0 }, Front }, { { 2, -1 }, Right } } } },
			{ EWarriorDungeonPiece::Crossroad, { FIntRect(0, -2, 2, 0), { { { 1, -2 }, Back }, { { 1, 0 }, Front }, { { 2, -1 }, Right }, { { 0, -1 }, Left } } } },
			{ EWarriorDungeonPiece::LongTunnel, { FIntRect(0, -4, 2, 0), { { { 1, -4 }, Back }, { { 1, 0 }, Front } } } },
			{ EWarriorDungeonPiece::MiddleTunnel, { FIntRect(0, -2, 2, 0), { { { 1, -2 }, Back }, { { 1, 0 }, Front } } } },
			{ EWarriorDungeonPiece::LongTunnelNearDoor, { FIntRect(0, -4, 2, 0), { { { 1, -4 }, Back }, { { 1, 0 }, Front }, { { 2, -1 }, Right } } } },
			{ EWarriorDungeonPiece::LongTunnelFarDoor, { FIntRect(0, -4, 2, 0), { { { 1, -4 }, Back }, { { 1, 0 }, Front }, { { 2, -3 }, Right } } } },
			{ EWarriorDungeonPiece::MiddleTunnelDoor, { FIntRect(0, -2, 2, 0), { { { 1, -2 }, Back }, { { 1, 0 }, Front }, { { 2, -1 }, Right } } } },
			{ EWarriorDungeonPiece::SmallRoom, { FIntRect(0, 0, 2, 2), { { { 1, 0 }, Back } } } },
		};
		return Shapes.FindChecked(Piece);
	}

	FIntPoint Turn(const FIntPoint& Point, int32 Turns)
	{
		switch (Turns & 3)
		{
		case 1:  return FIntPoint(-Point.Y, Point.X);
		case 2:  return FIntPoint(-Point.X, -Point.Y);
		case 3:  return FIntPoint(Point.Y, -Point.X);
		default: return Point;
		}
	}

	bool Overlaps(const FIntRect& A, const FIntRect& B)
	{
		return A.Min.X < B.Max.X && B.Min.X < A.Max.X && A.Min.Y < B.Max.Y && B.Min.Y < A.Max.Y;
	}

	class FLayoutBuilder
	{
	public:
		explicit FLayoutBuilder(FRandomStream& InRandom) : Random(InRandom) {}

		FWarriorDungeonLayout Layout;

		bool Build()
		{
			Layout = FWarriorDungeonLayout();

			// 플레이어 시작 자리는 맵에 고정돼 있어 입구 방도 늘 같은 자리에 놓는다.
			FWarriorDungeonPlacement& Entrance = Layout.Pieces.AddDefaulted_GetRef();
			Entrance.Role = EWarriorDungeonRole::Entrance;
			Entrance.Origin = FIntPoint(0, -1);
			Entrance.Turns = 3;

			const int32 HallCount = Random.RandRange(2, 3);
			const int32 LinkCount = HallCount + 2;
			// 거인 방 다음 길에는 옆방을 두지 않는다. 거기까지 왔으면 끝으로 간다.
			const TArray<bool> SideRooms = PickLinks(LinkCount, LinkCount - 1, Random.RandRange(2, 3));
			const TArray<bool> SmallRooms = PickLinks(LinkCount, LinkCount, Random.RandRange(1, 2));

			FOpenDoor At{ 0, 0 };
			EWarriorDungeonZone Zone = EWarriorDungeonZone::Shallow;
			for (int32 Link = 0; Link < LinkCount; ++Link)
			{
				const bool bGiant = Link == HallCount;
				const bool bDeepest = Link == HallCount + 1;
				const EWarriorDungeonRole Role = bDeepest ? EWarriorDungeonRole::Deepest : bGiant ? EWarriorDungeonRole::GiantHall : EWarriorDungeonRole::Hall;
				const EWarriorDungeonZone RoomZone = bGiant || bDeepest ? EWarriorDungeonZone::Deep : Link == 0 ? EWarriorDungeonZone::Shallow : EWarriorDungeonZone::Middle;

				if (!AddLinkAndRoom(At, SideRooms[Link], SmallRooms[Link], Zone, Role, RoomZone))
				{
					return false;
				}
				Zone = RoomZone;
			}
			return true;
		}

	private:
		struct FOpenDoor
		{
			int32 Piece = INDEX_NONE;
			int32 Door = 0;
		};

		FRandomStream& Random;

		TArray<bool> PickLinks(int32 LinkCount, int32 CandidateCount, int32 PickCount)
		{
			TArray<bool> Picked;
			Picked.Init(false, LinkCount);
			for (int32 Left = FMath::Min(PickCount, CandidateCount); Left > 0;)
			{
				bool& bPicked = Picked[Random.RandHelper(CandidateCount)];
				Left -= bPicked ? 0 : 1;
				bPicked = true;
			}
			return Picked;
		}

		static bool IsNarrow(EWarriorDungeonRole Role) { return Role == EWarriorDungeonRole::Passage || Role == EWarriorDungeonRole::SmallRoom; }

		bool CanPlace(const FWarriorDungeonPlacement& New) const
		{
			const FIntRect Rect = New.GetRect();
			const FIntRect& Limit = WarriorDungeonLayout::Bounds;
			if (Rect.Min.X < Limit.Min.X || Rect.Min.Y < Limit.Min.Y || Rect.Max.X > Limit.Max.X || Rect.Max.Y > Limit.Max.Y)
			{
				return false;
			}

			FIntRect Spaced = Rect;
			Spaced.InflateRect(1);
			for (int32 Index = 0; Index < Layout.Pieces.Num(); ++Index)
			{
				const FWarriorDungeonPlacement& Other = Layout.Pieces[Index];
				// 벽과 창살이 격자 밖으로 최대 70cm 나온다. 한 칸을 띄우되, 한 조각에 함께 붙은 통로와 작은 방은 폭이 같아 모서리만 닿는다.
				const bool bTouchCorner = IsNarrow(New.Role) && IsNarrow(Other.Role)
					&& (Other.Parent == New.Parent || Layout.Pieces[New.Parent].Parent == Index);
				if (Overlaps(Index == New.Parent || bTouchCorner ? Rect : Spaced, Other.GetRect()))
				{
					return false;
				}
			}
			return true;
		}

		/** EntryDoor가 At과 맞물리게 놓는다. 자리가 없으면 INDEX_NONE */
		int32 Attach(EWarriorDungeonPiece Piece, int32 EntryDoor, const FOpenDoor& At, EWarriorDungeonRole Role, EWarriorDungeonZone Zone)
		{
			const FWarriorDungeonDoor Target = Layout.Pieces[At.Piece].GetDoor(At.Door);
			const FWarriorDungeonDoor& Entry = GetShape(Piece).Doors[EntryDoor];

			FWarriorDungeonPlacement New;
			New.Piece = Piece;
			New.Role = Role;
			New.Zone = Zone;
			New.Parent = At.Piece;
			while (Turn(Entry.Direction, New.Turns) != Target.Direction * -1)
			{
				++New.Turns;
			}
			New.Origin = Target.Position - Turn(Entry.Position, New.Turns);
			return CanPlace(New) ? Layout.Pieces.Add(New) : INDEX_NONE;
		}

		bool AddTunnel(FOpenDoor& At, bool bSmallRoom, EWarriorDungeonZone Zone)
		{
			static constexpr EWarriorDungeonPiece Plain[] = { EWarriorDungeonPiece::LongTunnel, EWarriorDungeonPiece::MiddleTunnel };
			static constexpr EWarriorDungeonPiece WithDoor[] = { EWarriorDungeonPiece::LongTunnelNearDoor, EWarriorDungeonPiece::LongTunnelFarDoor, EWarriorDungeonPiece::MiddleTunnelDoor };

			const int32 EntryDoor = Random.RandHelper(2);
			const EWarriorDungeonPiece Piece = bSmallRoom ? WithDoor[Random.RandHelper(UE_ARRAY_COUNT(WithDoor))] : Plain[Random.RandHelper(UE_ARRAY_COUNT(Plain))];
			const int32 Tunnel = Attach(Piece, EntryDoor, At, EWarriorDungeonRole::Passage, Zone);
			if (Tunnel == INDEX_NONE
				|| (bSmallRoom && Attach(EWarriorDungeonPiece::SmallRoom, 0, { Tunnel, 2 }, EWarriorDungeonRole::SmallRoom, Zone) == INDEX_NONE))
			{
				return false;
			}
			At = { Tunnel, 1 - EntryDoor };
			return true;
		}

		/** 통로, 또는 통로 → 갈림길 → 통로. 옆방이 없는 갈림길은 길을 꺾는 데 쓴다. */
		bool AddLink(FOpenDoor& At, bool bSideRoom, bool bSmallRoom, EWarriorDungeonZone Zone)
		{
			const bool bJunction = bSideRoom || Random.FRand() < 0.6f;
			const bool bSmallRoomFirst = !bJunction || Random.FRand() < 0.5f;
			if (!AddTunnel(At, bSmallRoom && bSmallRoomFirst, Zone))
			{
				return false;
			}
			if (!bJunction)
			{
				return true;
			}

			const EWarriorDungeonPiece Piece = bSideRoom && Random.FRand() < 0.35f ? EWarriorDungeonPiece::Crossroad : EWarriorDungeonPiece::Fork;
			const int32 DoorCount = GetShape(Piece).Doors.Num();
			const int32 EntryDoor = Random.RandHelper(DoorCount);
			const int32 Junction = Attach(Piece, EntryDoor, At, EWarriorDungeonRole::Passage, Zone);
			if (Junction == INDEX_NONE)
			{
				return false;
			}

			TArray<int32, TInlineAllocator<4>> Exits;
			for (int32 Door = 0; Door < DoorCount; ++Door)
			{
				if (Door != EntryDoor)
				{
					Exits.Insert(Door, Random.RandHelper(Exits.Num() + 1));
				}
			}
			const TArray<FWarriorDungeonDoor>& Doors = GetShape(Piece).Doors;
			if (!bSideRoom && Doors[Exits[0]].Direction == Doors[EntryDoor].Direction * -1)
			{
				Exits.Swap(0, 1);
			}

			if (bSideRoom)
			{
				FOpenDoor Side{ Junction, Exits.Pop() };
				if (!AddTunnel(Side, false, Zone) || Attach(EWarriorDungeonPiece::Room, 0, Side, EWarriorDungeonRole::SideRoom, Zone) == INDEX_NONE)
				{
					return false;
				}
			}
			for (int32 Index = 1; Index < Exits.Num(); ++Index)
			{
				Layout.ClosedDoors.Add(Layout.Pieces[Junction].GetDoor(Exits[Index]));
			}

			At = { Junction, Exits[0] };
			return AddTunnel(At, bSmallRoom && !bSmallRoomFirst, Zone);
		}

		bool AddLinkAndRoom(FOpenDoor& At, bool bSideRoom, bool bSmallRoom, EWarriorDungeonZone LinkZone, EWarriorDungeonRole Role, EWarriorDungeonZone RoomZone)
		{
			const FOpenDoor Start = At;
			const int32 PieceCount = Layout.Pieces.Num();
			const int32 ClosedCount = Layout.ClosedDoors.Num();
			for (int32 Attempt = 0; Attempt < MaxLinkAttempts; ++Attempt)
			{
				if (AddLink(At, bSideRoom, bSmallRoom, LinkZone))
				{
					const bool bDeepest = Role == EWarriorDungeonRole::Deepest;
					const int32 EntryDoor = bDeepest ? 0 : Random.RandHelper(2);
					const int32 Room = Attach(bDeepest ? EWarriorDungeonPiece::Room : EWarriorDungeonPiece::Hall, EntryDoor, At, Role, RoomZone);
					if (Room != INDEX_NONE)
					{
						At = { Room, 1 - EntryDoor };
						return true;
					}
				}
				At = Start;
				Layout.Pieces.SetNum(PieceCount);
				Layout.ClosedDoors.SetNum(ClosedCount);
			}
			return false;
		}
	};
}

FIntRect FWarriorDungeonPlacement::GetRect() const
{
	const FIntRect& Local = GetShape(Piece).Rect;
	const FIntPoint A = Origin + Turn(Local.Min, Turns);
	const FIntPoint B = Origin + Turn(Local.Max, Turns);
	return FIntRect(A.ComponentMin(B), A.ComponentMax(B));
}

FTransform FWarriorDungeonPlacement::GetTransform() const
{
	return FTransform(FRotator(0.f, 90.f * Turns, 0.f), FVector(Origin.X, Origin.Y, 0.f) * WarriorDungeonLayout::CellSize);
}

FWarriorDungeonDoor FWarriorDungeonPlacement::GetDoor(int32 Index) const
{
	const FWarriorDungeonDoor& Local = GetShape(Piece).Doors[Index];
	return { Origin + Turn(Local.Position, Turns), Turn(Local.Direction, Turns) };
}

TConstArrayView<FWarriorDungeonDoor> WarriorDungeonLayout::GetDoors(EWarriorDungeonPiece Piece)
{
	return GetShape(Piece).Doors;
}

TOptional<FWarriorDungeonLayout> WarriorDungeonLayout::Generate(int32 Seed)
{
	FRandomStream Random(Seed);
	FLayoutBuilder Builder(Random);
	for (int32 Attempt = 0; Attempt < MaxLayoutAttempts; ++Attempt)
	{
		if (Builder.Build())
		{
			// 모양을 고르는 난수를 따로 둬야 조각 종류를 늘려도 같은 시드의 길이 그대로다.
			FRandomStream Look(static_cast<int32>(HashCombine(GetTypeHash(Seed), 0x4C4F4F4B)));
			for (FWarriorDungeonPlacement& Piece : Builder.Layout.Pieces)
			{
				Piece.Variant = Look.RandHelper(1 << 16);
			}
			return MoveTemp(Builder.Layout);
		}
	}
	return {};
}

int32 WarriorDungeonLayout::PickMiddleRoom(const FWarriorDungeonLayout& Layout, int32 Seed, float Chance)
{
	TArray<int32> Rooms;
	for (int32 Index = 0; Index < Layout.Pieces.Num(); ++Index)
	{
		const FWarriorDungeonPlacement& Piece = Layout.Pieces[Index];
		if (Piece.Zone == EWarriorDungeonZone::Middle && (Piece.Role == EWarriorDungeonRole::Hall || Piece.Role == EWarriorDungeonRole::SideRoom))
		{
			Rooms.Add(Index);
		}
	}
	FRandomStream Random(static_cast<int32>(HashCombine(GetTypeHash(Seed), 0x52415245)));
	return !Rooms.IsEmpty() && Random.FRand() < Chance ? Rooms[Random.RandHelper(Rooms.Num())] : INDEX_NONE;
}
