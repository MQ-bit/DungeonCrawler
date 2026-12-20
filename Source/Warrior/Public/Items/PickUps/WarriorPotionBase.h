// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/PickUps/WarriorPickUpBase.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorPotionBase.generated.h"


/**
 * 
 */
UCLASS()
class WARRIOR_API AWarriorPotionBase : public AWarriorPickUpBase
{
	GENERATED_BODY()

	public:
	EWarriorPotionType GetPotionType() const { return PotionType; }

	/** 허리띠에 들어갔을 때 부른다. */
	void Collect();

	protected:
	virtual void OnPickUpCollisionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "On Potion Consumed"))
	void BP_OnPotionConsumed();

	UPROPERTY(EditDefaultsOnly)
	EWarriorPotionType PotionType = EWarriorPotionType::Health;

};
