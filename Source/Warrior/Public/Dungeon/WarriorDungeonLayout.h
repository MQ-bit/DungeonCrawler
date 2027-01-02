#pragma once

#include "CoreMinimal.h"
#include "WarriorTypes/WarriorEnumTypes.h"
#include "WarriorDungeonLayout.generated.h"

UENUM()
enum class EWarriorDungeonPiece : uint8
{
	/** 문이 하나인 큰 방 */
	Room,
	/** 문 둘이 마주 보는 긴 방 */
	Hall,
	Fork,
	Crossroad,
	LongTunnel,
	MiddleTunnel,
	/** 작은 방으로 가는 옆문이 있는 통로. Near와 Far는 옆문이 두 번째 문에서 가까운지 먼지다. */
	LongTunnelNearDoor,
	LongTunnelFarDoor,
	MiddleTunnelDoor,
	SmallRoom
};

UENUM()
enum class EWarriorDungeonRole : uint8
{
	Passage,
	Entrance,
	Hall,
	SideRoom,
	SmallRoom,
	GiantHall,
	Deepest
};

/** 칸 단위의 문. 자리는 벽의 가운데이고 방향은 조각 바깥쪽이다. */
struct FWarriorDungeonDoor
{
	FIntPoint Position = FIntPoint::ZeroValue;
	FIntPoint Direction = FIntPoint::ZeroValue;
};

struct FWarriorDungeonPlacement
{
	EWarriorDungeonPiece Piece = EWarriorDungeonPiece::Room;
	EWarriorDungeonRole Role = EWarriorDungeonRole::Passage;
	EWarriorDungeonZone Zone = EWarriorDungeonZone::Shallow;
	FIntPoint Origin = FIntPoint::ZeroValue;
	/** 90도씩 도는 횟수 (언리얼 yaw 방향) */
	int32 Turns = 0;
	/** 이 조각이 붙은 조각. 입구 방만 INDEX_NONE이다. */
	int32 Parent = INDEX_NONE;
	/** 모양, 꾸밈, 상자 자리를 고르는 값 (0~65535) */
	int32 Variant = 0;

	FIntRect GetRect() const;
	FTransform GetTransform() const;
	FWarriorDungeonDoor GetDoor(int32 Index) const;
};

struct FWarriorDungeonLayout
{
	TArray<FWarriorDungeonPlacement> Pieces;
	/** 갈림길에서 길을 잇지 않아 막아야 하는 문 */
	TArray<FWarriorDungeonDoor> ClosedDoors;
};

/** 하수도 팩 조각을 잇는 던전 배치. 월드 없이 계산만 한다. */
namespace WarriorDungeonLayout
{
	/** 한 칸 4m. 팩의 큰 조각은 모두 이 격자에 맞고 문의 가운데가 칸 경계에 온다. */
	inline constexpr int32 CellSize = 400;

	/** 배치가 넘지 않는 범위(칸). 맵의 NavMeshBoundsVolume이 이 범위를 덮어야 한다. */
	inline const FIntRect Bounds(-8, -34, 60, 36);

	/** 앞의 두 문은 지나가는 문이고, 옆문 통로의 세 번째 문은 작은 방 문이다. */
	WARRIOR_API TConstArrayView<FWarriorDungeonDoor> GetDoors(EWarriorDungeonPiece Piece);

	/** 같은 시드는 늘 같은 배치를 만든다. 정해진 횟수 안에 못 만들면 비어 있다. */
	WARRIOR_API TOptional<FWarriorDungeonLayout> Generate(int32 Seed);

	/** Chance의 확률로 중간 구역의 홀이나 옆방 하나를 고른다. 같은 시드는 늘 같은 답이고, 안 나오는 판은 INDEX_NONE이다. */
	WARRIOR_API int32 PickMiddleRoom(const FWarriorDungeonLayout& Layout, int32 Seed, float Chance);
}
