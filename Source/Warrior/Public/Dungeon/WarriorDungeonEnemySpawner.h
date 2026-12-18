#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameModes/WarriorSurvialGameMode.h"
#include "WarriorTypes/WarriorEnumTypes.h"
#include "WarriorDungeonEnemySpawner.generated.h"

class AWarriorEnemyCharacter;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnDungeonEnemyKilled, AActor* /*Enemy*/, EWarriorDungeonZone /*Zone*/, const FVector& /*Location*/);

/** 던전 방 하나의 적. 출정할 때 종류마다 최소~최대 사이에서 굴려 한꺼번에 만든다. */
UCLASS()
class WARRIOR_API AWarriorDungeonEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	AWarriorDungeonEnemySpawner();

	UPROPERTY(EditInstanceOnly, Category = "Spawning")
	EWarriorDungeonZone Zone = EWarriorDungeonZone::Shallow;

	UPROPERTY(EditInstanceOnly, Category = "Spawning")
	TArray<FWarriorEnemyWaveSpawnerInfo> Enemies;

	UPROPERTY(EditInstanceOnly, Category = "Spawning", meta = (ClampMin = "0"))
	float SpawnRadius = 400.f;

	/** 이 생성기가 만든 적이 파괴되면 알린다. 레벨이 내려가는 중에는 알리지 않는다. */
	FOnDungeonEnemyKilled OnEnemyKilled;

	TArray<AWarriorEnemyCharacter*> SpawnEnemies();

private:
	UFUNCTION()
	void HandleSpawnedEnemyDestroyed(AActor* DestroyedActor);
};
