// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Weapons/WarriorWeaponBase.h"
#include "WarriorTypes/WarriorStructTypes.h"
#include "GameplayAbilitySpecHandle.h"
#include "WarriorHeroWeapon.generated.h"

/**
 * 
 */
UCLASS()
class WARRIOR_API AWarriorHeroWeapon : public AWarriorWeaponBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "WeaponData")
	FWarriorHeroWeaponData HeroWeaponData;

	/** 장비 컴포넌트가 스폰할 때 아이템 정의의 WeaponBaseDamage를 넣는다. */
	UPROPERTY(BlueprintReadOnly, Category = "WeaponData")
	float ItemBaseDamage = 0.f;

	UFUNCTION(BlueprintCallable)
	void AssignGrantedAbilitySpecHandles(const TArray<FGameplayAbilitySpecHandle>& InSpecHandles);

	UFUNCTION(BlueprintPure)
	TArray<FGameplayAbilitySpecHandle> GetGrantedAbilitySpecHandles() const;

	/** HeroWeaponData의 넣어 두는 자리(소켓 + 오프셋)에 붙인다. */
	UFUNCTION(BlueprintCallable)
	void AttachToHolster(USceneComponent* HolsterParent);

private:
	TArray<FGameplayAbilitySpecHandle> GrantedAbilitySpecHandles;
};
