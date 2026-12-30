// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapons/WarriorHeroWeapon.h"

#include "AnimInstances/Hero/WarriorHeroLinkedAnimLayer.h"
#include "Characters/WarriorHeroCharacter.h"

AWarriorHeroWeapon::AWarriorHeroWeapon()
{
	ScabbardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScabbardMesh"));
	ScabbardMesh->SetupAttachment(GetRootComponent());
	ScabbardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

bool AWarriorHeroWeapon::HasUnshieldedGrip() const
{
	return UnshieldedWeaponData.WeaponAnimLayerToLink != nullptr;
}

void AWarriorHeroWeapon::SelectGrip(bool bWithShield)
{
	if (HasUnshieldedGrip())
	{
		HeroWeaponData = bWithShield ? GetClass()->GetDefaultObject<AWarriorHeroWeapon>()->HeroWeaponData : UnshieldedWeaponData;
	}
}

void AWarriorHeroWeapon::AssignGrantedAbilitySpecHandles(const TArray<FGameplayAbilitySpecHandle>& InSpecHandles)
{
	GrantedAbilitySpecHandles = InSpecHandles;
}

TArray<FGameplayAbilitySpecHandle> AWarriorHeroWeapon::GetGrantedAbilitySpecHandles() const
{
	return GrantedAbilitySpecHandles;
}

void AWarriorHeroWeapon::AttachToHolster(USceneComponent* HolsterParent)
{
	const bool bWasAttached = GetRootComponent()->GetAttachParent() != nullptr;
	const FTransform PreviousWorldTransform = GetRootComponent()->GetComponentTransform();

	if (const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(HolsterParent->GetOwner()))
	{
		Hero->AttachToVisibleBody(GetRootComponent(), HeroWeaponData.HolsteredSocketName, HeroWeaponData.HolsteredOffset);
	}
	else
	{
		AttachToComponent(HolsterParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HeroWeaponData.HolsteredSocketName);
		GetRootComponent()->SetRelativeLocationAndRotation(HeroWeaponData.HolsteredOffset.GetLocation(), HeroWeaponData.HolsteredOffset.GetRotation());
	}

	// 칼을 뽑아도 칼집은 허리에 남아야 하므로, 칼을 넣은 자리 그대로 몸에 옮겨 붙인다
	USceneComponent* Body = GetRootComponent()->GetAttachParent();
	if (ScabbardMesh->GetStaticMesh() && ScabbardMesh->GetAttachParent() != Body)
	{
		ScabbardMesh->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, GetRootComponent()->GetAttachSocketName());
	}

	if (bWasAttached)
	{
		BlendAttachFrom(PreviousWorldTransform);
	}
}

void AWarriorHeroWeapon::BlendAttachFrom(const FTransform& PreviousWorldTransform)
{
	USceneComponent* Root = GetRootComponent();
	if (AttachBlendTime <= 0.f || !Root->GetAttachParent())
	{
		return;
	}

	AttachBlendTarget = Root->GetRelativeTransform();
	AttachBlendStart = PreviousWorldTransform.GetRelativeTransform(Root->GetAttachParent()->GetSocketTransform(Root->GetAttachSocketName()));
	AttachBlendStart.SetScale3D(AttachBlendTarget.GetScale3D());
	AttachBlendElapsed = 0.f;
	bAttachBlending = true;
	Root->SetRelativeTransform(AttachBlendStart);
	SetActorTickEnabled(true);
}

void AWarriorHeroWeapon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 블루프린트가 다른 이유로 틱을 켜도 붙은 자리를 건드리지 않게 한다
	if (!bAttachBlending)
	{
		return;
	}

	AttachBlendElapsed += DeltaSeconds;
	const float Alpha = AttachBlendTime > 0.f ? FMath::Clamp(AttachBlendElapsed / AttachBlendTime, 0.f, 1.f) : 1.f;
	FTransform Blended;
	Blended.Blend(AttachBlendStart, AttachBlendTarget, FMath::SmoothStep(0.f, 1.f, Alpha));
	GetRootComponent()->SetRelativeTransform(Blended);
	if (Alpha >= 1.f)
	{
		bAttachBlending = false;
		SetActorTickEnabled(false);
	}
}
