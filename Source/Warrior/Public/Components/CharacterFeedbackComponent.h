// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/PawnExtensionComponentBase.h"
#include "CharacterFeedbackComponent.generated.h"

class UNiagaraSystem;
class USoundAttenuation;
class USoundBase;

/** 캐릭터가 내는 소리와 맞았을 때의 피·불꽃. 걷기 클립은 서드파티라 노티파이를 넣지 않고 발 뼈의 움직임으로 발소리를 낸다. */
UCLASS()
class WARRIOR_API UCharacterFeedbackComponent : public UPawnExtensionComponentBase
{
	GENERATED_BODY()

public:
	UCharacterFeedbackComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * 발 하나가 바닥을 디딘 프레임에 참을 돌려준다.
	 * 디딘 발은 땅에 멈춰 있고 내딛는 발은 몸보다 빨리 나간다. 속도의 비로 가르므로 몸 크기나 걸음걸이를 가리지 않는다.
	 */
	static bool AdvanceFoot(bool& bSwinging, float FootSpeed, float BodySpeed);

	/** WeaponPoint에 가장 가까운 살갗에서 피나 불꽃이 튀고, 무기의 소리와 몸의 소리가 겹쳐 난다. */
	void PlayHit(const FVector& WeaponPoint, bool bHeavy, USoundBase* WeaponSound = nullptr, float WeaponPitch = 1.f) const;

	void PlaySwing() const;

	void PlaySoundHere(USoundBase* Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f) const;

	/** 비우면 거리와 상관없이 같은 크기로 들린다 */
	UPROPERTY(EditDefaultsOnly, Category = "Feedback")
	TObjectPtr<USoundAttenuation> Attenuation;

	/** 디딜 때 땅에 멈추는 뼈. 발목보다 발끝이 정확하다. */
	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Step")
	TArray<FName> FootBones = { TEXT("ball_l"), TEXT("ball_r") };

	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Step")
	TObjectPtr<USoundBase> StepSound;

	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Step", meta = (ClampMin = "0"))
	float StepVolume = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Step", meta = (ClampMin = "0.1"))
	float StepPitch = 1.f;

	/** 화면 밖이라 뼈가 갱신되지 않을 때 발소리 사이의 거리(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Step", meta = (ClampMin = "1"))
	float UnseenStride = 80.f;

	/** 공격 판정이 열릴 때마다 나는 휘두름 소리. 공격 몽타주에 소리 노티파이가 있는 적은 비워 둔다. */
	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Attack")
	TObjectPtr<USoundBase> SwingSound;

	/** 맞은 몸의 재질이 내는 소리 */
	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Hit")
	TObjectPtr<USoundBase> HitSound;

	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Hit", meta = (ClampMin = "0"))
	float HitVolume = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Hit")
	TObjectPtr<UNiagaraSystem> HitEffect;

	/** 강공격에 맞았을 때. 비우면 HitEffect를 키워 쓴다. */
	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Hit")
	TObjectPtr<UNiagaraSystem> HeavyHitEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Hit", meta = (ClampMin = "0"))
	float HitEffectScale = 1.f;

	/** 뼈에서 살갗까지의 거리(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Feedback|Hit", meta = (ClampMin = "0"))
	float SkinDepth = 8.f;

	UPROPERTY(Transient, VisibleInstanceOnly, Category = "Feedback|Step")
	int32 StepsTaken = 0;

private:
	struct FFoot
	{
		FVector Location = FVector::ZeroVector;
		bool bSwinging = false;
	};

	void Step(const FVector& Location, float BodySpeed);

	TArray<FFoot> Feet;
	float UnseenDistance = 0.f;
	float SinceLastStep = 0.f;
};
