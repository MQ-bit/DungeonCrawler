// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapons/WarriorWeaponBase.h"
#include "Components/BoxComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "WarriorFunctionLibrary.h"
#include "WarriorDebugHelper.h"
AWarriorWeaponBase::AWarriorWeaponBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	// 손의 자세가 정해진 뒤에 돌아야 이번 프레임의 무기 자리를 읽는다
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	WeaponCollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("WeaponCollisionBox"));
	WeaponCollisionBox->SetupAttachment(GetRootComponent());
	WeaponCollisionBox->SetBoxExtent(FVector(20.f));
	WeaponCollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponCollisionBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnCollisionBoxBeginOverlap);
	WeaponCollisionBox->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::OnCollisionBoxEndOverlap);
}

void AWarriorWeaponBase::SetHitDetectionEnabled(bool bEnable)
{
	WeaponCollisionBox->SetCollisionEnabled(bEnable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	LastBoxTransform.Reset();
	SetActorTickEnabled(WantsTick());
}

bool AWarriorWeaponBase::WantsTick() const
{
	return WeaponCollisionBox->IsQueryCollisionEnabled();
}

void AWarriorWeaponBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!WeaponCollisionBox->IsQueryCollisionEnabled())
	{
		return;
	}

	const FTransform Now = WeaponCollisionBox->GetComponentTransform();
	const TOptional<FTransform> Last = LastBoxTransform;
	LastBoxTransform = Now;
	if (Last.IsSet())
	{
		SweepSwing(Last.GetValue(), Now);
	}
}

void AWarriorWeaponBase::SweepSwing(const FTransform& From, const FTransform& To)
{
	const APawn* WeaponOwningPawn = GetInstigator<APawn>();
	if (!WeaponOwningPawn)
	{
		return;
	}

	// 겹침 검사는 프레임마다 한 자리만 본다. 휘두름은 몸을 도는 호이므로 직선이 아니라 호를 따라 나눠 봐야 앞에 선 적을 안쪽으로 비켜 가지 않는다
	constexpr float StepDegrees = 10.f;
	constexpr float StepDistance = 20.f;
	const FVector Pivot = WeaponOwningPawn->GetActorLocation();
	const FVector FromArm = From.GetLocation() - Pivot;
	const FVector ToArm = To.GetLocation() - Pivot;
	const FQuat ArmTurn = FQuat::FindBetweenVectors(FromArm, ToArm);
	const float Degrees = FMath::RadiansToDegrees(FMath::Max(ArmTurn.GetAngle(), From.GetRotation().AngularDistance(To.GetRotation())));
	const int32 Steps = FMath::CeilToInt(FMath::Max(Degrees / StepDegrees, FMath::Abs(ToArm.Size() - FromArm.Size()) / StepDistance));

	const FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponSwing), false, this);
	for (int32 Step = 1; Step < Steps; ++Step)
	{
		const float Alpha = static_cast<float>(Step) / Steps;
		const FVector Arm = FQuat::Slerp(FQuat::Identity, ArmTurn, Alpha).RotateVector(FromArm.GetSafeNormal()) * FMath::Lerp(FromArm.Size(), ToArm.Size(), Alpha);
		TArray<FOverlapResult> Overlaps;
		GetWorld()->OverlapMultiByObjectType(Overlaps, Pivot + Arm, FQuat::Slerp(From.GetRotation(), To.GetRotation(), Alpha), FCollisionObjectQueryParams(ECC_Pawn), WeaponCollisionBox->GetCollisionShape(), Params);
		for (const FOverlapResult& Overlap : Overlaps)
		{
			OnCollisionBoxBeginOverlap(WeaponCollisionBox, Overlap.GetActor(), Overlap.GetComponent(), Overlap.ItemIndex, false, FHitResult());
			// 맞힌 순간 처형으로 넘어가면 휘두름이 끊기고 맞힌 목록도 비워진다
			if (!WeaponCollisionBox->IsQueryCollisionEnabled())
			{
				return;
			}
		}
	}
}

void AWarriorWeaponBase::OnCollisionBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APawn* WeaponOwningPawn = GetInstigator<APawn>();
	if (!WeaponOwningPawn || !OtherActor || OtherActor == this || OtherActor == WeaponOwningPawn)
	{
		return;
	}

	if (APawn* HitPawn = Cast<APawn>(OtherActor))
	{
		if (UWarriorFunctionLibrary::IsTargetPawnHostile(WeaponOwningPawn, HitPawn))
		{
			OnWeaponHitTarget.ExecuteIfBound(OtherActor);
		}

		//TODO:Implement hit check for enemy characters
	}
}

void AWarriorWeaponBase::OnCollisionBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APawn* WeaponOwningPawn = GetInstigator<APawn>();
	if (!WeaponOwningPawn || !OtherActor || OtherActor == this || OtherActor == WeaponOwningPawn)
	{
		return;
	}

	if (APawn* HitPawn = Cast<APawn>(OtherActor))
	{
		if (UWarriorFunctionLibrary::IsTargetPawnHostile(WeaponOwningPawn, HitPawn))
		{
			
			OnWeaponHitTarget.ExecuteIfBound(OtherActor);

		}
		//TODO:Implement hit check for enemy characters
	}
}

