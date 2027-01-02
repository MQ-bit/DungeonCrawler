#include "Dungeon/WarriorTreasureChest.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "EngineUtils.h"

namespace
{
	/** 여는 모션이 마지막에 뚜껑을 들어 올리는 시간 */
	constexpr float LidLiftSeconds = 0.35f;
}

AWarriorTreasureChest::AWarriorTreasureChest()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(GetRootComponent());
	Blocker->SetBoxExtent(FVector(27.f, 48.f, 30.f));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetRootComponent());
	LidHinge = CreateDefaultSubobject<USceneComponent>(TEXT("LidHinge"));
	LidHinge->SetupAttachment(GetRootComponent());
	LidMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LidMesh"));
	LidMesh->SetupAttachment(LidHinge);
	LidMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UnopenedLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("UnopenedLight"));
	UnopenedLight->SetupAttachment(GetRootComponent());
	UnopenedLight->SetRelativeLocation(FVector(70.f, 0.f, 110.f));
	UnopenedLight->SetIntensityUnits(ELightUnits::Candelas);
	UnopenedLight->SetIntensity(9.f);
	UnopenedLight->SetAttenuationRadius(350.f);
	UnopenedLight->SetLightFColor(FColor(255, 178, 126));
	UnopenedLight->SetCastShadows(false);
}

void AWarriorTreasureChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bOpening)
	{
		OpeningElapsed += DeltaSeconds;
	}
	const bool bLidUp = bOpened || (bOpening && OpeningElapsed >= OpenSeconds - LidLiftSeconds);
	LidAlpha = FMath::FInterpConstantTo(LidAlpha, bLidUp ? 1.f : 0.f, DeltaSeconds, 1.f / LidLiftSeconds);
	LidHinge->SetRelativeRotation(FRotator(LidOpenDegrees * FMath::SmoothStep(0.f, 1.f, LidAlpha), 0.f, 0.f));

	if (!bOpening && LidAlpha == (bOpened ? 1.f : 0.f))
	{
		SetActorTickEnabled(false);
	}
}

AWarriorTreasureChest* AWarriorTreasureChest::FindNearestOpenable(const AActor& Opener)
{
	AWarriorTreasureChest* Nearest = nullptr;
	for (TActorIterator<AWarriorTreasureChest> It(Opener.GetWorld()); It; ++It)
	{
		if (It->CanBeOpenedBy(Opener) && (!Nearest || It->GetSquaredDistanceTo(&Opener) < Nearest->GetSquaredDistanceTo(&Opener)))
		{
			Nearest = *It;
		}
	}
	return Nearest;
}

bool AWarriorTreasureChest::CanBeOpenedBy(const AActor& Opener) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Opener.GetActorLocation());
	return !bOpened && !bOpening && Local.X > 0.f && Local.Size2D() <= ReachDistance && FMath::Abs(Local.Z) <= ReachDistance;
}

void AWarriorTreasureChest::BeginOpening(float Seconds)
{
	bOpening = true;
	OpenSeconds = Seconds;
	OpeningElapsed = 0.f;
	SetActorTickEnabled(true);
}

void AWarriorTreasureChest::CancelOpening()
{
	bOpening = false;
}

void AWarriorTreasureChest::FinishOpening()
{
	if (bOpened)
	{
		return;
	}
	bOpening = false;
	bOpened = true;
	// 블루프린트에서 이 빛 아래에 붙인 촛불의 불꽃도 함께 끈다
	constexpr bool bPropagateToChildren = true;
	UnopenedLight->SetVisibility(false, bPropagateToChildren);
	SetActorTickEnabled(true);
	OnChestOpened.Broadcast(*this);
}

float AWarriorTreasureChest::GetOpenProgress() const
{
	return bOpening && OpenSeconds > 0.f ? FMath::Clamp(OpeningElapsed / OpenSeconds, 0.f, 1.f) : 0.f;
}

FVector AWarriorTreasureChest::GetStandLocation() const
{
	return GetActorTransform().TransformPosition(FVector(StandDistance, 0.f, 0.f));
}

FVector AWarriorTreasureChest::GetDropLocation(int32 Index) const
{
	constexpr float SideGap = 80.f;
	constexpr float RowGap = 60.f;
	// 바닥에 묻히지 않게 띄운다. 줍기 액터가 바닥을 찾아 내려놓는다
	return GetActorTransform().TransformPosition(FVector(StandDistance + RowGap * (Index / 2), Index % 2 == 0 ? SideGap : -SideGap, 50.f));
}
