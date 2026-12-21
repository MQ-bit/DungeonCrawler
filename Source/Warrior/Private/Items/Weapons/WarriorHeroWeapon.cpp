// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapons/WarriorHeroWeapon.h"

#include "Characters/WarriorHeroCharacter.h"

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
}
