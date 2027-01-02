// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AnimInstances/WarriorBaseAnimInstance.h"
#include "WarriorHeroLinkedAnimLayer.generated.h"

class UWarriorHeroAnimInstance;
/**
 * 
 */
UCLASS()
class WARRIOR_API UWarriorHeroLinkedAnimLayer : public UWarriorBaseAnimInstance
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, meta = (BlueprintThreadSafe))
	UWarriorHeroAnimInstance* GetHeroAnimInstance() const;

	/** 적을 고정했거나 막는 중이라 몸이 카메라나 적을 보며 걷는 상태. 고정한 채 전력 질주할 때는 달리는 쪽을 본다 */
	UFUNCTION(BlueprintPure, meta = (BlueprintThreadSafe))
	bool IsStrafing() const;
};
