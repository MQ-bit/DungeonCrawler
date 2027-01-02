#include "Items/PickUps/WarriorItemPickup.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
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

	// 유료 에셋을 뺀 공개 레포에서는 아이템 모델이 없어 이 구가 그대로 보인다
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

	RarityLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RarityLight"));
	RarityLight->SetupAttachment(PickUpCollisionSphere);
	RarityLight->SetIntensityUnits(ELightUnits::Candelas);
	// 낮고 좁게 둬 바닥만 물들인다. 넓히면 옆에 선 주인공의 다리까지 등급 색이 된다
	RarityLight->SetIntensity(0.2f);
	RarityLight->SetAttenuationRadius(75.f);
	RarityLight->SetCastShadows(false);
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
	for (USkeletalMeshComponent* ArmorMesh : ArmorMeshes)
	{
		ArmorMesh->DestroyComponent();
	}
	ArmorMeshes.Reset();

	const AWarriorItemPickup* Defaults = GetDefault<AWarriorItemPickup>();
	const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
	const FLinearColor RarityColor = WarriorItemDisplay::GetRarityColor(Item.Rarity);

	FHitResult Floor;
	const FVector Location = GetActorLocation();
	// 던전 방 바닥은 WorldStatic이 아니어서 오브젝트 종류로는 찾을 수 없다
	const bool bFloor = GetWorld()->LineTraceSingleByChannel(Floor, Location, Location - FVector(0.f, 0.f, 300.f), ECC_Visibility, FCollisionQueryParams(NAME_None, false, this));
	const FVector FloorOffset(0.f, 0.f, bFloor ? -Floor.Distance : 0.f);
	RarityLight->SetLightColor(RarityColor);
	// 같은 세기로 켜면 파랑과 보라가 어두워서 높은 등급이 덜 띈다
	RarityLight->SetIntensity(Defaults->RarityLight->Intensity / RarityColor.GetLuminance());
	RarityLight->SetRelativeLocation(FloorOffset + FVector(0.f, 0.f, 30.f));

	// shortcut: 모델을 동기 로드한다. 떨어질 때 끊김이 보이면 비동기 로드로 바꾼다
	UStaticMesh* Mesh = Definition ? (Definition->WeaponMesh.IsNull() ? Definition->ShieldMesh : Definition->WeaponMesh).LoadSynchronous() : nullptr;
	const FTransform ModelTransform = Definition ? Definition->GroundTransform * FTransform(FloorOffset) : FTransform::Identity;
	if (Definition)
	{
		for (const FWarriorArmorPart& Part : Definition->ArmorParts)
		{
			USkeletalMesh* PartMesh = Definition->GroundMesh.LoadSynchronous();
			if (!PartMesh)
			{
				PartMesh = Part.Mesh.LoadSynchronous();
			}
			if (!PartMesh)
			{
				continue;
			}
			USkeletalMeshComponent* ArmorMesh = NewObject<USkeletalMeshComponent>(this);
			ArmorMesh->SetSkeletalMeshAsset(PartMesh);
			ArmorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			// 켜 두면 갑옷의 천이 바닥을 뚫고 흘러내린다
			ArmorMesh->bDisableClothSimulation = true;
			if (UMaterialInterface* Material = Part.Material.LoadSynchronous())
			{
				for (int32 Index = 0; Index < ArmorMesh->GetNumMaterials(); ++Index)
				{
					ArmorMesh->SetMaterial(Index, Material);
				}
			}
			ArmorMesh->SetupAttachment(PickUpCollisionSphere);
			ArmorMesh->SetRelativeTransform(ModelTransform);
			ArmorMesh->RegisterComponent();
			ArmorMeshes.Add(ArmorMesh);
		}
	}

	ItemMesh->SetVisibility(ArmorMeshes.IsEmpty());
	ItemMesh->EmptyOverrideMaterials();
	if (Mesh)
	{
		ItemMesh->SetStaticMesh(Mesh);
		ItemMesh->SetRelativeTransform(ModelTransform);
		return;
	}
	ItemMesh->SetStaticMesh(Defaults->ItemMesh->GetStaticMesh());
	ItemMesh->SetRelativeTransform(Defaults->ItemMesh->GetRelativeTransform());
	ItemMesh->SetMaterial(0, Defaults->ItemMesh->GetMaterial(0));
	if (UMaterialInstanceDynamic* Material = ItemMesh->CreateDynamicMaterialInstance(0))
	{
		Material->SetVectorParameterValue(TEXT("Color"), RarityColor);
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
