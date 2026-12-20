// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapons/WarriorHeroWeapon.h"

AWarriorHeroWeapon::AWarriorHeroWeapon()
{
	ScabbardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScabbardMesh"));
	ScabbardMesh->SetupAttachment(GetRootComponent());
	ScabbardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
	AttachToComponent(HolsterParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HeroWeaponData.HolsteredSocketName);
	GetRootComponent()->SetRelativeLocationAndRotation(HeroWeaponData.HolsteredOffset.GetLocation(), HeroWeaponData.HolsteredOffset.GetRotation());

	// 칼을 뽑아도 칼집은 허리에 남아야 하므로, 칼을 넣은 자리 그대로 몸에 옮겨 붙인다
	if (ScabbardMesh->GetStaticMesh() && ScabbardMesh->GetAttachParent() != HolsterParent)
	{
		ScabbardMesh->AttachToComponent(HolsterParent, FAttachmentTransformRules::KeepWorldTransform, HeroWeaponData.HolsteredSocketName);
	}
}
