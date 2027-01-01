#include "Dungeon/WarriorDungeonDistance.h"
#include "Dungeon/WarriorDungeonLayout.h"

namespace
{
	constexpr int32 TexelsPerCell = WarriorDungeonLayout::CellSize / FWarriorDungeonDistance::TexelSize;

	/** 벽과 기둥이 바닥 칸 밖으로 나온다. 화면에서 그 벽까지 같은 값으로 칠한다. */
	constexpr int32 WallTexels = 3;

	constexpr int32 WayInSteps = 6;

	FIntPoint ToTexel(int32 Index)
	{
		const int32 Width = FWarriorDungeonDistance::GetSize().X;
		return FIntPoint(Index % Width, Index / Width);
	}

	int32 ToTexelIndex(const FIntPoint& Texel)
	{
		const FIntPoint Size = FWarriorDungeonDistance::GetSize();
		return Texel.X >= 0 && Texel.Y >= 0 && Texel.X < Size.X && Texel.Y < Size.Y ? Texel.Y * Size.X + Texel.X : INDEX_NONE;
	}
}

FIntPoint FWarriorDungeonDistance::GetSize()
{
	return WarriorDungeonLayout::Bounds.Size() * TexelsPerCell;
}

FVector2D FWarriorDungeonDistance::GetOrigin()
{
	return FVector2D(WarriorDungeonLayout::Bounds.Min) * WarriorDungeonLayout::CellSize;
}

FWarriorDungeonDistance::FWarriorDungeonDistance(const FWarriorDungeonLayout& Layout, const FVector& Goal)
{
	const FIntPoint Size = GetSize();
	TArray<int32> Pieces;
	Pieces.Init(INDEX_NONE, Size.X * Size.Y);
	for (int32 Piece = 0; Piece < Layout.Pieces.Num(); ++Piece)
	{
		FIntRect Rect = Layout.Pieces[Piece].GetRect();
		Rect -= WarriorDungeonLayout::Bounds.Min;
		for (int32 Y = Rect.Min.Y * TexelsPerCell; Y < Rect.Max.Y * TexelsPerCell; ++Y)
		{
			for (int32 X = Rect.Min.X * TexelsPerCell; X < Rect.Max.X * TexelsPerCell; ++X)
			{
				Pieces[Y * Size.X + X] = Piece;
			}
		}
	}

	Meters.Init(MAX_flt, Pieces.Num());
	Next.Init(INDEX_NONE, Pieces.Num());
	const int32 GoalIndex = ToIndex(Goal);
	if (GoalIndex == INDEX_NONE || Pieces[GoalIndex] == INDEX_NONE)
	{
		Meters.Reset();
		return;
	}

	using FOpen = TPair<float, int32>;
	const auto Nearer = [](const FOpen& A, const FOpen& B) { return A.Key < B.Key; };
	TArray<FOpen> Open;
	Meters[GoalIndex] = 0.f;
	Open.HeapPush(FOpen(0.f, GoalIndex), Nearer);
	while (!Open.IsEmpty())
	{
		FOpen From;
		Open.HeapPop(From, Nearer);
		if (From.Key > Meters[From.Value])
		{
			continue;
		}
		Farthest = From.Key;
		for (int32 Y = -1; Y <= 1; ++Y)
		{
			for (int32 X = -1; X <= 1; ++X)
			{
				const int32 To = ToTexelIndex(ToTexel(From.Value) + FIntPoint(X, Y));
				if (To == INDEX_NONE || Pieces[To] == INDEX_NONE)
				{
					continue;
				}
				// 이웃해 있어도 문으로 이어진 조각(부모와 자식)이 아니면 벽이다
				const int32 A = Pieces[From.Value];
				const int32 B = Pieces[To];
				const bool bDoor = (X == 0 || Y == 0) && (Layout.Pieces[A].Parent == B || Layout.Pieces[B].Parent == A);
				const float Distance = From.Key + (X != 0 && Y != 0 ? UE_SQRT_2 : 1.f) * TexelSize / 100.f;
				if ((A == B || bDoor) && Distance < Meters[To])
				{
					Meters[To] = Distance;
					Next[To] = From.Value;
					Open.HeapPush(FOpen(Distance, To), Nearer);
				}
			}
		}
	}

	for (int32 Pass = 0; Pass < WallTexels; ++Pass)
	{
		const TArray<float> Before = Meters;
		for (int32 Index = 0; Index < Meters.Num(); ++Index)
		{
			for (const FIntPoint& Side : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				const int32 Beside = ToTexelIndex(ToTexel(Index) + Side);
				if (Before[Index] == MAX_flt && Beside != INDEX_NONE)
				{
					Meters[Index] = FMath::Min(Meters[Index], Before[Beside]);
				}
			}
		}
	}
	for (float& Value : Meters)
	{
		Value = FMath::Min(Value, Farthest);
	}
}

float FWarriorDungeonDistance::GetMeters(const FVector& Location) const
{
	const int32 Index = ToIndex(Location);
	return Meters.IsValidIndex(Index) ? Meters[Index] : Farthest;
}

FVector2D FWarriorDungeonDistance::GetWayIn(const FVector& Location) const
{
	const int32 Start = ToIndex(Location);
	int32 Index = Start;
	for (int32 Step = 0; Step < WayInSteps && Next.IsValidIndex(Index) && Next[Index] != INDEX_NONE; ++Step)
	{
		Index = Next[Index];
	}
	return Index == Start ? FVector2D::ZeroVector : FVector2D(ToTexel(Index) - ToTexel(Start)).GetSafeNormal();
}

int32 FWarriorDungeonDistance::ToIndex(const FVector& Location) const
{
	const FVector2D Local = (FVector2D(Location) - GetOrigin()) / TexelSize;
	return ToTexelIndex(FIntPoint(FMath::FloorToInt32(Local.X), FMath::FloorToInt32(Local.Y)));
}
