// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/CharacterFeedbackComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

UCharacterFeedbackComponent::UCharacterFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// 이번 프레임의 자세가 정해진 뒤에 발 자리를 읽는다
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

bool UCharacterFeedbackComponent::AdvanceFoot(bool& bSwinging, float FootSpeed, float BodySpeed)
{
	if (FootSpeed > BodySpeed * 1.3f)
	{
		bSwinging = true;
	}
	else if (bSwinging && FootSpeed < BodySpeed * 0.6f)
	{
		bSwinging = false;
		return true;
	}
	return false;
}

void UCharacterFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	SinceLastStep += DeltaTime;
	const ACharacter* Character = GetOwningPawn<ACharacter>();
	const USkeletalMeshComponent* Mesh = Character->GetMesh();
	const float BodySpeed = Character->GetVelocity().Size2D();
	constexpr float MinBodySpeed = 40.f;
	if (!StepSound || DeltaTime <= 0.f || BodySpeed < MinBodySpeed || !Character->GetCharacterMovement()->IsMovingOnGround())
	{
		Feet.Reset();
		return;
	}

	// 적은 화면 밖에서 뼈를 갱신하지 않는다. 등 뒤에서 다가오는 발소리도 들리도록 걸은 거리로 센다
	if (!Mesh->bRecentlyRendered && Mesh->VisibilityBasedAnimTickOption != EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones)
	{
		Feet.Reset();
		UnseenDistance += BodySpeed * DeltaTime;
		if (UnseenDistance >= UnseenStride)
		{
			UnseenDistance = 0.f;
			Step(Character->GetActorLocation() - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight()), BodySpeed);
		}
		return;
	}

	const bool bFirstFrame = Feet.Num() != FootBones.Num();
	Feet.SetNum(FootBones.Num());
	for (int32 Index = 0; Index < FootBones.Num(); ++Index)
	{
		FFoot& Foot = Feet[Index];
		const FVector Now = Mesh->GetBoneLocation(FootBones[Index]);
		const float FootSpeed = FVector::Dist2D(Now, Foot.Location) / DeltaTime;
		Foot.Location = Now;
		if (!bFirstFrame && AdvanceFoot(Foot.bSwinging, FootSpeed, BodySpeed))
		{
			Step(Now, BodySpeed);
		}
	}
}

void UCharacterFeedbackComponent::Step(const FVector& Location, float BodySpeed)
{
	// 제자리에서 방향을 틀면 두 발이 잇달아 끌린다. 전력 질주의 걸음 간격(0.25초쯤)보다 짧은 것만 거른다
	constexpr float MinStepInterval = 0.15f;
	if (SinceLastStep < MinStepInterval)
	{
		return;
	}
	SinceLastStep = 0.f;
	++StepsTaken;
	const float SpeedVolume = FMath::GetMappedRangeValueClamped(FVector2f(100.f, 600.f), FVector2f(0.5f, 1.f), BodySpeed);
	// 바닥에 붙은 소리는 가림 검사가 바닥에 막히므로 조금 띄운다
	PlaySoundHere(StepSound, Location + FVector(0.f, 0.f, 20.f), StepVolume * SpeedVolume, StepPitch);
}

void UCharacterFeedbackComponent::PlayHit(const FVector& WeaponPoint, bool bHeavy, USoundBase* WeaponSound, float WeaponPitch) const
{
	const USkeletalMeshComponent* Mesh = GetOwningPawn<ACharacter>()->GetMesh();
	FVector Wound = WeaponPoint;
	FVector Bone;
	// 판정 상자는 칼날보다 커서 그 자리에 그리면 허공에서 튄다. 손에 쥔 무기의 뼈를 고르지 않게 몸(물리 에셋)에 있는 뼈부터 찾는다
	if (Mesh->FindClosestBone(WeaponPoint, &Bone, 0.f, true) != NAME_None || Mesh->FindClosestBone(WeaponPoint, &Bone) != NAME_None)
	{
		Wound = Bone + (WeaponPoint - Bone).GetClampedToMaxSize(SkinDepth);
	}

	const float Volume = bHeavy ? 1.25f : 1.f;
	const float Pitch = bHeavy ? 0.88f : 1.f;
	PlaySoundHere(WeaponSound, Wound, Volume, Pitch * WeaponPitch);
	PlaySoundHere(HitSound, Wound, Volume * HitVolume, Pitch);

	UNiagaraSystem* Effect = bHeavy && HeavyHitEffect ? HeavyHitEffect : HitEffect;
	if (Effect)
	{
		const float Scale = HitEffectScale * (bHeavy && !HeavyHitEffect ? 1.5f : 1.f);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Effect, Wound, (WeaponPoint - Wound).Rotation(), FVector(Scale));
	}
}

void UCharacterFeedbackComponent::PlaySwing() const
{
	PlaySoundHere(SwingSound, GetOwner()->GetActorLocation());
}

void UCharacterFeedbackComponent::PlaySoundHere(USoundBase* Sound, const FVector& Location, float Volume, float Pitch) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, Volume, Pitch * FMath::FRandRange(0.94f, 1.06f), 0.f, Attenuation);
	}
}
