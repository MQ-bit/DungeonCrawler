#pragma once

#include "CoreMinimal.h"
#include "Dungeon/WarriorDungeonDistance.h"
#include "GameFramework/Actor.h"
#include "WarriorDarkness.generated.h"

class AWarriorHeroCharacter;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPostProcessComponent;
class UTexture2D;
struct FWarriorDungeonLayout;

USTRUCT()
struct FWarriorDarknessStage
{
	GENERATED_BODY()

	/** 밀려오기 전에 멈춰 있는 시간(초) */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float WaitSeconds = 30.f;

	/** 밀려오는 시간(초) */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "1"))
	float AdvanceSeconds = 60.f;

	/** 다 밀려온 뒤 안전하게 남는 거리의 비율. 1이 던전 전체다. */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0", ClampMax = "1"))
	float SafeRatio = 1.f;

	/** 어둠 속에서 초마다 받는 피해(최대 체력의 %) */
	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float DamagePercent = 2.f;
};

/** 판을 시작하고 얼마가 지났을 때의 어둠 */
struct FWarriorDarknessState
{
	/** 출구에서 걸어서 이 거리(m) 안은 안전하다. */
	float SafeMeters = 0.f;
	/** 지금 기다리거나 밀려오는 구간의 남은 시간 */
	float SecondsLeft = 0.f;
	float DamagePercent = 0.f;
	bool bAdvancing = false;
	bool bFinished = false;
};

/** 가장 깊은 방의 출구를 향해 통로를 따라 밀려오는 어둠. 그 안에서는 초마다 피해를 받는다. */
UCLASS()
class WARRIOR_API AWarriorDarkness : public AActor
{
	GENERATED_BODY()

public:
	AWarriorDarkness();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditDefaultsOnly, Category = "Darkness")
	TArray<FWarriorDarknessStage> Stages;

	/** 끝까지 밀려와도 남는 거리(m). 출구가 있는 방을 덮어야 탈출할 수 있다. */
	UPROPERTY(EditDefaultsOnly, Category = "Darkness", meta = (ClampMin = "0"))
	float MinSafeMeters = 20.f;

	/** 후처리 재질. 파라미터는 Distance(거리 지도), SafeMeters, Origin, Size다. */
	UPROPERTY(EditDefaultsOnly, Category = "Darkness")
	TObjectPtr<UMaterialInterface> Material;

	void Init(const FWarriorDungeonLayout& Layout, const FVector& Exit);

	void Begin();
	/** 그 자리에서 멈추고 피해를 주지 않는다. */
	void Stop();
	bool IsRunning() const { return bRunning; }

	void Advance(float DeltaSeconds);

	FWarriorDarknessState GetState() const;

	/** 어둠까지 걸어가는 거리(m). 어둠 속이면 음수다. */
	float GetMetersToDark(const FVector& Location) const;

	FVector2D GetWayIn(const FVector& Location) const { return Distance.GetWayIn(Location); }

private:
	void DamageHero();
	void UpdateMaterial() const;

	UPROPERTY(VisibleAnywhere, Category = "Darkness")
	TObjectPtr<UPostProcessComponent> PostProcess;

	UPROPERTY()
	TObjectPtr<UTexture2D> DistanceTexture;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MaterialInstance;

	FWarriorDungeonDistance Distance;
	float Elapsed = 0.f;
	float SinceDamage = 0.f;
	bool bRunning = false;
};
