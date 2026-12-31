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
	AWarriorHeroWeapon();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "WeaponData")
	FWarriorHeroWeaponData HeroWeaponData;

	/** 방패 없이 들었을 때 HeroWeaponData 대신 쓸 데이터(동작, 막기, 능력). WeaponAnimLayerToLink가 비어 있으면 방패가 있든 없든 HeroWeaponData를 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "WeaponData")
	FWarriorHeroWeaponData UnshieldedWeaponData;

	/** 장비 컴포넌트가 스폰할 때 아이템 정의의 WeaponBaseDamage를 넣는다. */
	UPROPERTY(BlueprintReadOnly, Category = "WeaponData")
	float ItemBaseDamage = 0.f;

	/** 손과 넣는 자리 사이를 옮겨 붙을 때 이어 주는 시간(초). 0이면 바로 옮긴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "WeaponData", meta = (ClampMin = "0.0"))
	float AttachBlendTime = 0.f;

	bool HasUnshieldedGrip() const;

	/** 방패 유무에 맞는 데이터로 HeroWeaponData를 바꾼다. 꺼낼 때 받은 능력과 애님 레이어가 엇갈리지 않게 넣어 둔 상태에서 부른다. */
	void SelectGrip(bool bWithShield);

	UFUNCTION(BlueprintCallable)
	void AssignGrantedAbilitySpecHandles(const TArray<FGameplayAbilitySpecHandle>& InSpecHandles);

	UFUNCTION(BlueprintPure)
	TArray<FGameplayAbilitySpecHandle> GetGrantedAbilitySpecHandles() const;

	/** HeroWeaponData의 넣어 두는 자리(소켓 + 오프셋)에 붙인다. 주인공이면 보이는 몸에 옮긴 자리를 쓴다. */
	UFUNCTION(BlueprintCallable)
	void AttachToHolster(USceneComponent* HolsterParent);

	/** 붙는 자리를 바꾼 직후에 부른다. 바꾸기 전 월드 자리에서 새 자리까지 AttachBlendTime 동안 이어 준다. */
	void BlendAttachFrom(const FTransform& PreviousWorldTransform);

	virtual void Tick(float DeltaSeconds) override;

	FORCEINLINE UStaticMeshComponent* GetScabbardMesh() const { return ScabbardMesh; }

protected:
	virtual bool WantsTick() const override { return bAttachBlending || Super::WantsTick(); }

	/** 칼집. 메시를 넣은 무기만 보이고, 무기를 넣은 자세 기준으로 칼날을 감싸게 배치한다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapons")
	TObjectPtr<UStaticMeshComponent> ScabbardMesh;

private:
	TArray<FGameplayAbilitySpecHandle> GrantedAbilitySpecHandles;

	FTransform AttachBlendStart;
	FTransform AttachBlendTarget;
	float AttachBlendElapsed = 0.f;
	bool bAttachBlending = false;
};
