// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Animation/AnimNotifies/AnimNotify_PlaySound.h"
#include "WarriorAnimNotifies.generated.h"

/** 공격 몽타주에서 이 지점부터 다음 공격이 이 공격을 끊고 이어진다. 콤보의 마지막 타에는 두지 않아 되돌림을 끝까지 보인다. */
UCLASS(meta = (DisplayName = "Combo Link"))
class WARRIOR_API UAnimNotify_ComboLink : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};

/** 처형 몽타주에서 무기가 닿는 순간 게임을 잠깐 멈춘다. 처형의 피해는 시작할 때 한 번에 들어가 평소의 히트스톱이 걸리지 않는다. */
UCLASS(meta = (DisplayName = "Hit Stop"))
class WARRIOR_API UAnimNotify_HitStop : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warrior", meta = (ClampMin = "0"))
	float Seconds = 0.12f;
};

/** 적 몽타주의 소리. 서드파티 큐에는 거리 감쇠가 없어 멀리서도 바로 옆처럼 들리므로 캐릭터의 감쇠를 입혀 튼다. */
UCLASS(meta = (DisplayName = "Play Character Sound"))
class WARRIOR_API UAnimNotify_CharacterSound : public UAnimNotify_PlaySound
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};

/** 꺼내기·넣기 몽타주에서 왼손이 등에 닿을 때 시작해 방패를 옮기고, 무기를 쥐고 놓는 이벤트 뒤에 끝난다. 그 전에 몽타주가 끊기면 방패를 무기에 맞춰 되돌린다. */
UCLASS(meta = (DisplayName = "Shield Placement"))
class WARRIOR_API UAnimNotifyState_ShieldPlacement : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warrior")
	bool bOnBack = false;
};
