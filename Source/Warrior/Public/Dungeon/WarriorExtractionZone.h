#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WarriorExtractionZone.generated.h"

class AWarriorHeroCharacter;
class UBoxComponent;
struct FOnAttributeChangeData;

DECLARE_MULTICAST_DELEGATE(FOnExtractionCompleted);

/** 출구. 켜져 있는 동안 주인공이 안에서 버티면 탈출을 알린다. 체력이 줄거나 나가면 처음부터 다시 버틴다. */
UCLASS()
class WARRIOR_API AWarriorExtractionZone : public AActor
{
	GENERATED_BODY()

public:
	AWarriorExtractionZone();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Extraction", meta = (ClampMin = "0.1"))
	float HoldSeconds = 3.f;

	/** 완료되면 한 번만 알린다. */
	FOnExtractionCompleted OnExtractionCompleted;

	/** 켜고 끌 때마다 진행을 0으로 돌린다. */
	void SetZoneActive(bool bActive);

	void AdvanceHold(float DeltaSeconds);

	/** 0~1 */
	float GetProgress() const;

	/** 물리 겹침이 아니라 박스 안에 위치가 있는지로 본다. */
	bool IsActorInside(const AActor* Actor) const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	AWarriorHeroCharacter* FindHero();
	void HandleHeroHealthChanged(const FOnAttributeChangeData& Data);

	UPROPERTY(VisibleAnywhere, Category = "Extraction")
	TObjectPtr<UBoxComponent> Box;

	TWeakObjectPtr<AWarriorHeroCharacter> CachedHero;
	FDelegateHandle HealthChangedHandle;

	float HeldSeconds = 0.f;
	bool bZoneActive = false;
	bool bCompleted = false;
};
