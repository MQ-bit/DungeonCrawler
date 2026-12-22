#include "Dungeon/WarriorDungeonEnemySpawner.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Components/BillboardComponent.h"
#include "Engine/World.h"
#include "NavigationSystem.h"

AWarriorDungeonEnemySpawner::AWarriorDungeonEnemySpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
#if WITH_EDITORONLY_DATA
	if (UBillboardComponent* Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite")))
	{
		Sprite->SetupAttachment(GetRootComponent());
	}
#endif
}

TArray<AWarriorEnemyCharacter*> AWarriorDungeonEnemySpawner::SpawnEnemies()
{
	TArray<AWarriorEnemyCharacter*> Spawned;
	UWorld* World = GetWorld();
	if (!World)
	{
		return Spawned;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	for (const FWarriorEnemyWaveSpawnerInfo& Info : Enemies)
	{
		UClass* EnemyClass = Info.SoftEnemyClassToSpawn.LoadSynchronous();
		if (!EnemyClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: enemy class %s could not be loaded"), *GetName(), *Info.SoftEnemyClassToSpawn.ToString());
			continue;
		}

		const int32 Count = FMath::RandRange(Info.MinPerSpawnCount, Info.MaxPerSpawnCount);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			FVector RandomLocation;
			FVector Location = UNavigationSystemV1::K2_GetRandomLocationInNavigableRadius(this, GetActorLocation(), RandomLocation, SpawnRadius)
				? RandomLocation : GetActorLocation();
			// 서바이벌 모드와 같이 바닥에 묻히지 않게 띄워서 만든다.
			Location.Z += 150.f;
			const FRotator Rotation(0.f, FMath::FRandRange(-180.f, 180.f), 0.f);

			if (AWarriorEnemyCharacter* Enemy = World->SpawnActor<AWarriorEnemyCharacter>(EnemyClass, Location, Rotation, Params))
			{
				Enemy->OnDestroyed.AddUniqueDynamic(this, &ThisClass::HandleSpawnedEnemyDestroyed);
				Spawned.Add(Enemy);
			}
		}
	}
	return Spawned;
}

void AWarriorDungeonEnemySpawner::HandleSpawnedEnemyDestroyed(AActor* DestroyedActor)
{
	// 레벨을 내릴 때도 적마다 Destroyed가 불린다. 그때 드롭을 만들면 안 된다.
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || !DestroyedActor)
	{
		return;
	}
	OnEnemyKilled.Broadcast(DestroyedActor, Zone, DestroyedActor->GetActorLocation());
}
