#pragma once

#include "CoreMinimal.h"

struct FWarriorDungeonLayout;

/** 던전 바닥을 1m 칸으로 나눠 한 자리까지 걸어가는 거리를 잰 지도. 월드 없이 계산만 한다. */
struct WARRIOR_API FWarriorDungeonDistance
{
	static constexpr int32 TexelSize = 100;

	/** WarriorDungeonLayout::Bounds를 덮는 칸 수 */
	static FIntPoint GetSize();
	static FVector2D GetOrigin();

	FWarriorDungeonDistance() = default;
	FWarriorDungeonDistance(const FWarriorDungeonLayout& Layout, const FVector& Goal);

	bool IsValid() const { return !Meters.IsEmpty(); }

	/** 벽 두께만큼은 가까운 바닥의 값이고, 던전 밖은 가장 먼 값이다. */
	float GetMeters(const FVector& Location) const;

	float GetFarthestMeters() const { return Farthest; }

	/** 몇 걸음 앞의 길이 있는 쪽. 목적지이거나 던전 밖이면 0이다. */
	FVector2D GetWayIn(const FVector& Location) const;

	/** 줄 단위로 늘어놓은 칸마다의 거리(m) */
	TConstArrayView<float> GetTexels() const { return Meters; }

private:
	int32 ToIndex(const FVector& Location) const;

	TArray<float> Meters;
	/** 목적지 쪽 다음 칸. 바닥이 아니면 INDEX_NONE */
	TArray<int32> Next;
	float Farthest = 0.f;
};
