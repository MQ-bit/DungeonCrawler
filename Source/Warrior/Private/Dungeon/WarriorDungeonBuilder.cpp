#include "Dungeon/WarriorDungeonBuilder.h"
#include "Algo/Count.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dungeon/WarriorDarkness.h"
#include "Dungeon/WarriorDungeonEnemySpawner.h"
#include "Dungeon/WarriorExtractionZone.h"
#include "Dungeon/WarriorTreasureChest.h"
#include "Engine/World.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

namespace
{
	constexpr int32 MaxRebuilds = 5;

	/** 길찾기 작업은 조금씩 나뉘어 쌓여서 도중에도 잠깐씩 비어 보인다. 이만큼 계속 비어야 끝난 것이다. */
	constexpr double NavigationIdleSeconds = 0.5;

	/** 안쪽 벽의 가운데. 벽에 붙인 사다리 앞에 선다 */
	const FVector ExitInRoom(-800.f, -1440.f, 100.f);

	struct FChestSpot
	{
		FVector Location;
		float Yaw;
	};

	/** 문 맞은편이나 옆 벽에 등을 대고 방 안쪽을 보는 자리 */
	TConstArrayView<FChestSpot> GetChestSpots(EWarriorDungeonPiece Piece)
	{
		static const FChestSpot Room[] = { { FVector(-1040.f, -1530.f, 0.f), 90.f }, { FVector(-560.f, -1530.f, 0.f), 90.f }, { FVector(-1530.f, -800.f, 0.f), 0.f }, { FVector(-70.f, -800.f, 0.f), 180.f } };
		static const FChestSpot Hall[] = { { FVector(1530.f, 1500.f, 0.f), 180.f }, { FVector(1530.f, 2300.f, 0.f), 180.f }, { FVector(70.f, 900.f, 0.f), 0.f }, { FVector(70.f, 1700.f, 0.f), 0.f } };
		static const FChestSpot SmallRoom[] = { { FVector(400.f, 730.f, 0.f), -90.f }, { FVector(70.f, 450.f, 0.f), 0.f }, { FVector(730.f, 450.f, 0.f), 180.f } };
		switch (Piece)
		{
		case EWarriorDungeonPiece::Room:      return Room;
		case EWarriorDungeonPiece::Hall:      return Hall;
		case EWarriorDungeonPiece::SmallRoom: return SmallRoom;
		default:                              return {};
		}
	}

	/** 팩의 조각과 소품은 모두 움직이는 물건으로 저장돼 있어, 그대로 두면 조명마다 매 프레임 그림자를 새로 그린다. */
	void MakeStatic(AActor* Actor)
	{
		if (!Actor)
		{
			return;
		}
		Actor->GetRootComponent()->SetMobility(EComponentMobility::Static);
		Actor->ForEachComponent<UStaticMeshComponent>(false, [](UStaticMeshComponent* Mesh) { Mesh->SetMobility(EComponentMobility::Static); });
	}
}

AWarriorDungeonBuilder::AWarriorDungeonBuilder()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RareMiddleEnemy = TSoftClassPtr<AWarriorEnemyCharacter>(FSoftObjectPath(TEXT("/Game/DungeonCrawler/Characters/Enemies/Werewolf/BP_Werewolf.BP_Werewolf_C")));
}

void AWarriorDungeonBuilder::BeginPlay()
{
	Super::BeginPlay();

	if (const int32 UrlSeed = FCString::Atoi(GetWorld()->URL.GetOption(TEXT("Seed="), TEXT("0"))); UrlSeed != 0)
	{
		Seed = UrlSeed;
	}
	if (Seed == 0)
	{
		Seed = FMath::RandRange(1, MAX_int32 - MaxRebuilds);
	}
	Build();
}

void AWarriorDungeonBuilder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Navigation || Navigation->GetNumRemainingBuildTasks() > 0)
	{
		LastBusyTime = Now;
		return;
	}
	if (Now - LastBusyTime < NavigationIdleSeconds)
	{
		return;
	}

	const TOptional<FVector> Unreachable = FindUnreachableGoal();
	if (!Unreachable && !Goals.IsEmpty())
	{
		bReady = true;
		SetActorTickEnabled(false);
		UE_LOG(LogTemp, Display, TEXT("Dungeon seed %d is ready"), Seed);
	}
	else if (RebuildCount < MaxRebuilds)
	{
		UE_LOG(LogTemp, Error, TEXT("Dungeon seed %d cannot reach %s, trying the next seed"), Seed, *Unreachable.Get(FVector::ZeroVector).ToCompactString());
		++RebuildCount;
		++Seed;
		Clear();
		Build();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Dungeon could not be built, last seed %d"), Seed);
		SetActorTickEnabled(false);
	}
}

void AWarriorDungeonBuilder::Build()
{
	LastBusyTime = GetWorld()->GetTimeSeconds();
	const TOptional<FWarriorDungeonLayout> Generated = WarriorDungeonLayout::Generate(Seed);
	if (!Generated)
	{
		return;
	}
	Layout = *Generated;
	UE_LOG(LogTemp, Display, TEXT("Dungeon seed %d: %d pieces"), Seed, Layout.Pieces.Num());

	for (const FWarriorDungeonPlacement& Piece : Layout.Pieces)
	{
		const FWarriorDungeonPieceClasses* Choices = PieceClasses.Find(Piece.Piece);
		if (!Choices || Choices->Classes.IsEmpty())
		{
			UE_LOG(LogTemp, Error, TEXT("%s has no class for %s"), *GetName(), *UEnum::GetValueAsString(Piece.Piece));
			continue;
		}
		MakeStatic(SpawnPiece(Choices->Classes[Piece.Variant % Choices->Classes.Num()], Piece.GetTransform()));
		AddLights(Piece);
		AddTorches(Piece);
		AddDressing(Piece);
		BuildRoom(Piece);
	}

	for (const FWarriorDungeonDoor& Door : Layout.ClosedDoors)
	{
		CloseDoor(Door);
	}
}

void AWarriorDungeonBuilder::Clear()
{
	for (AActor* Actor : SpawnedActors)
	{
		if (Actor)
		{
			Actor->Destroy();
		}
	}
	for (UPointLightComponent* Light : Lights)
	{
		Light->DestroyComponent();
	}
	SpawnedActors.Reset();
	Lights.Reset();
	Goals.Reset();
	Layout = FWarriorDungeonLayout();
}

AActor* AWarriorDungeonBuilder::SpawnPiece(UClass* Class, const FTransform& Transform)
{
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = Class ? GetWorld()->SpawnActor<AActor>(Class, Transform, Params) : nullptr;
	if (Actor)
	{
		SpawnedActors.Add(Actor);
	}
	return Actor;
}

void AWarriorDungeonBuilder::AddDressing(const FWarriorDungeonPlacement& Piece)
{
	const FWarriorDungeonDressings* Choices = Piece.Role == EWarriorDungeonRole::Passage ? PassageDressings.Find(Piece.Piece) : Dressings.Find(Piece.Role);
	if (!Choices || Choices->Variants.IsEmpty())
	{
		return;
	}
	// 한 판에서 같은 쓰임새의 방끼리, 그리고 통로끼리는 다른 벌이 차례로 나온다
	const auto SameRole = [&Piece](const FWarriorDungeonPlacement& Other) { return Other.Role == Piece.Role; };
	const int32 Earlier = Algo::CountIf(MakeArrayView(Layout.Pieces.GetData(), &Piece - Layout.Pieces.GetData()), SameRole);
	const int32 Turn = (Layout.Pieces.FindByPredicate(SameRole)->Variant >> 4) + Earlier;
	for (const FWarriorDungeonProp& Prop : Choices->Variants[Turn % Choices->Variants.Num()].Props)
	{
		MakeStatic(SpawnPiece(Prop.Class, Prop.Transform * Piece.GetTransform()));
	}
}

void AWarriorDungeonBuilder::BuildRoom(const FWarriorDungeonPlacement& Piece)
{
	if (Piece.Role == EWarriorDungeonRole::Passage)
	{
		return;
	}
	const FTransform Transform = Piece.GetTransform();

	if (Piece.Role == EWarriorDungeonRole::Entrance || Piece.Role == EWarriorDungeonRole::Deepest)
	{
		SpawnPiece(ExitClass ? ExitClass.Get() : AWarriorExtractionZone::StaticClass(), FTransform(ExitInRoom) * Transform);
		Goals.Add(Transform.TransformPosition(ExitInRoom));
	}
	if (Piece.Role == EWarriorDungeonRole::Deepest)
	{
		if (AWarriorDarkness* Darkness = Cast<AWarriorDarkness>(SpawnPiece(DarknessClass, FTransform::Identity)))
		{
			Darkness->Init(Layout, Goals.Last());
		}
	}

	const FWarriorDungeonEnemySet* Enemies = nullptr;
	switch (Piece.Role)
	{
	case EWarriorDungeonRole::Hall:
	case EWarriorDungeonRole::SideRoom:  Enemies = RoomEnemies.Find(Piece.Zone); break;
	case EWarriorDungeonRole::GiantHall: Enemies = &GiantHallEnemies; break;
	case EWarriorDungeonRole::Deepest:   Enemies = &DeepestEnemies; break;
	default:                             break;
	}
	if (Enemies)
	{
		const bool bHall = Piece.Piece == EWarriorDungeonPiece::Hall;
		const FVector Center = bHall ? FVector(800.f, 1600.f, 150.f) : FVector(-800.f, -800.f, 150.f);
		if (AWarriorDungeonEnemySpawner* Spawner = Cast<AWarriorDungeonEnemySpawner>(SpawnPiece(AWarriorDungeonEnemySpawner::StaticClass(), FTransform(Center) * Transform)))
		{
			Spawner->Zone = Piece.Zone;
			Spawner->Enemies = Enemies->Enemies;
			if (&Piece - Layout.Pieces.GetData() == WarriorDungeonLayout::PickMiddleRoom(Layout, Seed, RareMiddleEnemyChance))
			{
				FWarriorEnemyWaveSpawnerInfo& Rare = Spawner->Enemies.AddDefaulted_GetRef();
				Rare.SoftEnemyClassToSpawn = RareMiddleEnemy;
				Rare.MinPerSpawnCount = Rare.MaxPerSpawnCount = 1;
			}
			Spawner->SpawnRadius = bHall ? 600.f : 500.f;
		}
		Goals.Add(Transform.TransformPosition(Center));
	}

	const bool bHasChest = Piece.Role == EWarriorDungeonRole::SideRoom || Piece.Role == EWarriorDungeonRole::SmallRoom
		|| Piece.Role == EWarriorDungeonRole::GiantHall || Piece.Role == EWarriorDungeonRole::Deepest;
	if (bHasChest)
	{
		const TConstArrayView<FChestSpot> Spots = GetChestSpots(Piece.Piece);
		const FChestSpot& Spot = Spots[(Piece.Variant >> 8) % Spots.Num()];
		if (AWarriorTreasureChest* Chest = Cast<AWarriorTreasureChest>(SpawnPiece(ChestClass, FTransform(FRotator(0.f, Spot.Yaw, 0.f), Spot.Location) * Transform)))
		{
			Chest->Zone = Piece.Zone;
			Chest->ItemCount = Piece.Role == EWarriorDungeonRole::GiantHall || Piece.Role == EWarriorDungeonRole::Deepest ? 2 : 1;
			Goals.Add(Chest->GetStandLocation());
		}
	}
}

void AWarriorDungeonBuilder::CloseDoor(const FWarriorDungeonDoor& Door)
{
	const FVector Outward(Door.Direction.X, Door.Direction.Y, 0.f);
	const FVector Along = FVector::UpVector.Cross(Outward);
	const FVector Center = FVector(Door.Position.X, Door.Position.Y, 0.f) * WarriorDungeonLayout::CellSize;
	AActor* Gate = SpawnPiece(ClosedDoorClass, FTransform(Along.Rotation(), Center - Along * WarriorDungeonLayout::CellSize));
	if (!Gate)
	{
		return;
	}
	// 팩의 문은 문짝이 열린 채라 그 틈으로 맵 밖에 나갈 수 있다.
	Gate->ForEachComponent<UStaticMeshComponent>(false, [](UStaticMeshComponent* Mesh) { Mesh->SetRelativeRotation(FRotator::ZeroRotator); });

	UStaticMeshComponent* Backdrop = NewObject<UStaticMeshComponent>(Gate);
	Backdrop->SetupAttachment(Gate->GetRootComponent());
	Backdrop->SetStaticMesh(GateBackdropMesh);
	Backdrop->SetMaterial(0, GateBackdropMaterial);
	Backdrop->SetCastShadow(false);
	Backdrop->RegisterComponent();
	Backdrop->SetWorldTransform(FTransform(Along.Rotation(), Center + Outward * 60.f + FVector(0.f, 0.f, 400.f), FVector(8.f, 0.1f, 8.f)));
	MakeStatic(Gate);
	MakeStatic(SpawnPiece(ClosedDoorPropClass, FTransform((-Outward).Rotation() - FRotator(0.f, 90.f, 0.f), Center)));
}

void AWarriorDungeonBuilder::AddLights(const FWarriorDungeonPlacement& Piece)
{
	TArray<FVector, TInlineAllocator<3>> Spots;
	float Intensity = 80.f;
	switch (Piece.Piece)
	{
	case EWarriorDungeonPiece::Room:
		Spots = { FVector(-500.f, -500.f, 520.f), FVector(-1100.f, -1200.f, 520.f) };
		break;
	case EWarriorDungeonPiece::Hall:
		Spots = { FVector(800.f, 800.f, 520.f), FVector(800.f, 1600.f, 520.f), FVector(800.f, 2400.f, 520.f) };
		break;
	case EWarriorDungeonPiece::SmallRoom:
		Spots = { FVector(400.f, 400.f, 360.f) };
		Intensity = 30.f;
		break;
	case EWarriorDungeonPiece::LongTunnel:
	case EWarriorDungeonPiece::LongTunnelNearDoor:
	case EWarriorDungeonPiece::LongTunnelFarDoor:
		Spots = { FVector(400.f, -800.f, 520.f) };
		break;
	case EWarriorDungeonPiece::Fork:
	case EWarriorDungeonPiece::Crossroad:
		Spots = { FVector(400.f, -400.f, 520.f) };
		break;
	default:
		break;
	}

	for (const FVector& Spot : Spots)
	{
		// 긴 직선에서 먼 방의 그림자까지 그리면 프레임이 두 배로 걸린다
		AddLight(Piece.GetTransform().TransformPosition(Spot), Intensity, FColor(255, 178, 126), 1600.f, 6500.f);
		MakeStatic(SpawnPiece(LampClass, FTransform(Spot) * Piece.GetTransform()));
	}
}

void AWarriorDungeonBuilder::AddTorches(const FWarriorDungeonPlacement& Piece)
{
	constexpr float Height = 230.f;
	// 벽에 붙이면 벽만 하얗게 타고 방은 밝아지지 않는다
	constexpr float TorchLightFromWall = 90.f;
	constexpr float TorchLightCandelas = 22.f;
	struct FWallSpot
	{
		FVector From;
		FVector ToWall;
	};
	TArray<FWallSpot, TInlineAllocator<4>> Spots;
	const FVector Left(-1.f, 0.f, 0.f);
	const FVector Right(1.f, 0.f, 0.f);
	const FVector Front(0.f, 1.f, 0.f);
	switch (Piece.Piece)
	{
	case EWarriorDungeonPiece::Room:
		Spots = { { FVector(-800.f, -800.f, Height), Left }, { FVector(-800.f, -800.f, Height), Right } };
		break;
	case EWarriorDungeonPiece::Hall:
		Spots = { { FVector(800.f, 800.f, Height), Left }, { FVector(800.f, 800.f, Height), Right }, { FVector(800.f, 2400.f, Height), Left }, { FVector(800.f, 2400.f, Height), Right } };
		break;
	case EWarriorDungeonPiece::SmallRoom:
		Spots = { { FVector(400.f, 400.f, Height), Front } };
		break;
	case EWarriorDungeonPiece::LongTunnel:
	case EWarriorDungeonPiece::LongTunnelNearDoor:
	case EWarriorDungeonPiece::LongTunnelFarDoor:
		Spots = { { FVector(400.f, -800.f, Height), Left } };
		break;
	case EWarriorDungeonPiece::MiddleTunnel:
	case EWarriorDungeonPiece::MiddleTunnelDoor:
	case EWarriorDungeonPiece::Fork:
		Spots = { { FVector(400.f, -400.f, Height), Left } };
		break;
	default:
		break;
	}

	const FTransform Transform = Piece.GetTransform();
	for (const FWallSpot& Spot : Spots)
	{
		const FVector From = Transform.TransformPosition(Spot.From);
		const FVector ToWall = Transform.TransformVectorNoScale(Spot.ToWall);
		FHitResult Hit;
		if (!TorchClass || !GetWorld()->LineTraceSingleByChannel(Hit, From, From + ToWall * 1000.f, ECC_Visibility))
		{
			continue;
		}
		// 팩의 횃불은 +Y가 벽에서 나오는 쪽이다
		MakeStatic(SpawnPiece(TorchClass, FTransform(FRotator(0.f, (-ToWall).Rotation().Yaw - 90.f, 0.f), Hit.ImpactPoint)));
		// 그림자를 켜면 홀 한 프레임이 절반쯤 더 걸린다. 이웃한 조각은 3m 넘게 떨어져 있어 벽 너머로 새는 빛은 보이지 않는다
		AddLight(Hit.ImpactPoint - ToWall * TorchLightFromWall + FVector(0.f, 0.f, 75.f), TorchLightCandelas, FColor(255, 160, 90), 800.f, 4000.f)->SetCastShadows(false);
	}
}

UPointLightComponent* AWarriorDungeonBuilder::AddLight(const FVector& Location, float Intensity, const FColor& Color, float Radius, float DrawDistance)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(GetRootComponent());
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(Intensity);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(Radius);
	Light->MaxDrawDistance = DrawDistance;
	Light->MaxDistanceFadeRange = DrawDistance * 0.3f;
	Light->RegisterComponent();
	Light->SetWorldLocation(Location);
	Lights.Add(Light);
	return Light;
}

TOptional<FVector> AWarriorDungeonBuilder::FindUnreachableGoal() const
{
	// 첫 자리는 출발점이다. 자기 자신까지의 길은 점이 하나뿐이라 유효하지 않다고 나온다.
	for (const FVector& Goal : TConstArrayView<FVector>(Goals).RightChop(1))
	{
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), Goals[0], Goal);
		if (!Path || !Path->IsValid() || Path->IsPartial())
		{
			return Goal;
		}
	}
	return {};
}
