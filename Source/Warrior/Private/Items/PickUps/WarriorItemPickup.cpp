#include "Items/PickUps/WarriorItemPickup.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Items/WarriorItemDefinition.h"
#include "Items/WarriorItemDisplay.h"
#include "Items/WarriorItemRolling.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "WarriorGameInstance.h"

AWarriorItemPickup::AWarriorItemPickup()
{
	PickUpCollisionSphere->InitSphereRadius(100.f);
	PickUpCollisionSphere->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::OnPickUpCollisionSphereEndOverlap);

	// shortcut: 아이템 메시가 없어서 엔진 기본 구를 등급 색으로 칠한다. 아이템별 메시가 생기면 정의에서 가져온다
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(PickUpCollisionSphere);
	ItemMesh->SetRelativeScale3D(FVector(0.3f));
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereMesh.Succeeded())
	{
		ItemMesh->SetStaticMesh(SphereMesh.Object);
	}
	if (ShapeMaterial.Succeeded())
	{
		ItemMesh->SetMaterial(0, ShapeMaterial.Object);
	}
}

AWarriorItemPickup* AWarriorItemPickup::SpawnPickup(UWorld* World, const FWarriorItemInstance& Item, const FVector& Location)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWarriorItemPickup* Pickup = World->SpawnActor<AWarriorItemPickup>(Location, FRotator::ZeroRotator, Params);
	if (Pickup)
	{
		Pickup->SetItem(Item);
	}
	return Pickup;
}

void AWarriorItemPickup::SetItem(const FWarriorItemInstance& InItem)
{
	Item = InItem;
	if (UMaterialInstanceDynamic* Material = ItemMesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), WarriorItemDisplay::GetRarityColor(Item.Rarity));
	}
}

void AWarriorItemPickup::BeginPlay()
{
	Super::BeginPlay();

	if (!PlacedDefinitionId.IsValid())
	{
		return;
	}
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(PlacedDefinitionId);
	if (!Definition)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no item definition %s"), *GetName(), *PlacedDefinitionId.ToString());
		return;
	}
	const UWarriorGameInstance* GameInstance = GetGameInstance<UWarriorGameInstance>();
	FRandomStream Stream(FMath::Rand());
	SetItem(WarriorItemRolling::MakeItemInstance(*Definition, PlacedRarity,
		GameInstance ? TConstArrayView<FWarriorAffixRangeRow>(GameInstance->GetAffixRanges()) : TConstArrayView<FWarriorAffixRangeRow>(), Stream));
}

void AWarriorItemPickup::OnPickUpCollisionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(OtherActor))
	{
		Hero->GetHeroInventoryComponent()->RegisterNearbyPickup(this);
	}
}

void AWarriorItemPickup::OnPickUpCollisionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(OtherActor))
	{
		Hero->GetHeroInventoryComponent()->UnregisterNearbyPickup(this);
	}
}
