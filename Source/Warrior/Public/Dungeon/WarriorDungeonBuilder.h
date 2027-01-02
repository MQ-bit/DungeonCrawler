#pragma once

#include "CoreMinimal.h"
#include "Dungeon/WarriorDungeonLayout.h"
#include "GameFramework/Actor.h"
#include "GameModes/WarriorSurvialGameMode.h"
#include "WarriorDungeonBuilder.generated.h"

class AWarriorDarkness;
class AWarriorExtractionZone;
class AWarriorTreasureChest;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;

USTRUCT()
struct FWarriorDungeonPieceClasses
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<AActor>> Classes;
};

USTRUCT()
struct FWarriorDungeonProp
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TSubclassOf<AActor> Class;

	/** 방 조각의 로컬 좌표 */
	UPROPERTY(EditAnywhere)
	FTransform Transform;
};

/** 방 하나의 꾸밈 한 벌 */
USTRUCT()
struct FWarriorDungeonDressing
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<FWarriorDungeonProp> Props;
};

USTRUCT()
struct FWarriorDungeonDressings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<FWarriorDungeonDressing> Variants;
};

USTRUCT()
struct FWarriorDungeonEnemySet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<FWarriorEnemyWaveSpawnerInfo> Enemies;
};

/** 판을 시작할 때 던전을 짓는다. 조각, 조명, 적 생성기, 상자, 출구를 놓고 길찾기가 끝나면 준비된다. */
UCLASS()
class WARRIOR_API AWarriorDungeonBuilder : public AActor
{
	GENERATED_BODY()

public:
	AWarriorDungeonBuilder();

	virtual void Tick(float DeltaSeconds) override;

	/** 0이면 판마다 새로 뽑는다. 맵 주소의 ?Seed=숫자가 먼저다. */
	UPROPERTY(EditAnywhere, Category = "Dungeon")
	int32 Seed = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TMap<EWarriorDungeonPiece, FWarriorDungeonPieceClasses> PieceClasses;

	/** 갈림길의 남는 쪽을 막는 문. 원점이 문의 왼쪽 아래이고 +X로 8m를 덮는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AActor> ClosedDoorClass;

	/** 막은 문 앞에 덧대 열 수 없는 문으로 보이게 하는 물건. 원점이 문 가운데 바닥이고 +Y가 통로 안쪽이다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AActor> ClosedDoorPropClass;

	/** 막은 문 바로 뒤에 세우는 1m 정육면체 메시. 팩의 벽은 바깥에서 뚫려 보여 창살 사이로 다른 방이 비친다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TObjectPtr<UStaticMesh> GateBackdropMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TObjectPtr<UMaterialInterface> GateBackdropMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AWarriorTreasureChest> ChestClass;

	/** 벽에 거는 횃불. 원점이 벽에 닿고 +Y가 방 안쪽이다. 비우면 걸지 않는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AActor> TorchClass;

	/** 천장 조명 자리에 매다는 등. 원점이 불꽃 높이이고 쇠사슬이 천장 너머까지 올라간다. 비우면 빛만 켠다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AActor> LampClass;

	/** 입구 방과 가장 깊은 방의 출구. -Y 쪽 1.6m 뒤에 벽이 있다. 비우면 선 상자만 보인다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AWarriorExtractionZone> ExitClass;

	/** 가장 깊은 방의 출구를 향해 밀려오는 어둠. 비우면 시간 압박이 없다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSubclassOf<AWarriorDarkness> DarknessClass;

	/** 홀과 옆방의 적. 구역마다 하나 */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TMap<EWarriorDungeonZone, FWarriorDungeonEnemySet> RoomEnemies;

	/** 중간 구역의 방 하나에 가끔 더해지는 적. 한 판에 많아야 하나다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TSoftClassPtr<AWarriorEnemyCharacter> RareMiddleEnemy;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon", meta = (ClampMin = "0", ClampMax = "1"))
	float RareMiddleEnemyChance = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	FWarriorDungeonEnemySet GiantHallEnemies;

	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	FWarriorDungeonEnemySet DeepestEnemies;

	/** 방 쓰임새마다 꾸밈 여러 벌 가운데 하나를 고른다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TMap<EWarriorDungeonRole, FWarriorDungeonDressings> Dressings;

	/** 통로는 모양마다 길이와 옆문 자리가 달라 꾸밈을 따로 고른다. */
	UPROPERTY(EditDefaultsOnly, Category = "Dungeon")
	TMap<EWarriorDungeonPiece, FWarriorDungeonDressings> PassageDressings;

	/** 길찾기까지 끝나 출정할 수 있는지 */
	bool IsReady() const { return bReady; }

	const FWarriorDungeonLayout& GetLayout() const { return Layout; }

protected:
	virtual void BeginPlay() override;

private:
	void Build();
	void Clear();
	void AddDressing(const FWarriorDungeonPlacement& Piece);
	void BuildRoom(const FWarriorDungeonPlacement& Piece);
	void CloseDoor(const FWarriorDungeonDoor& Door);
	void AddLights(const FWarriorDungeonPlacement& Piece);
	void AddTorches(const FWarriorDungeonPlacement& Piece);
	UPointLightComponent* AddLight(const FVector& Location, float Intensity, const FColor& Color, float Radius, float DrawDistance);
	AActor* SpawnPiece(UClass* Class, const FTransform& Transform);
	/** 입구에서 걸어갈 수 없는 첫 자리. 모두 갈 수 있으면 비어 있다. */
	TOptional<FVector> FindUnreachableGoal() const;

	FWarriorDungeonLayout Layout;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> SpawnedActors;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Lights;

	/** 입구에서 걸어갈 수 있어야 하는 자리 */
	TArray<FVector> Goals;

	/** 길찾기 작업이 마지막으로 남아 있던 시각 */
	double LastBusyTime = 0.0;
	int32 RebuildCount = 0;
	bool bReady = false;
};
