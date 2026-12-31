#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WarriorTypes/WarriorEnumTypes.h"
#include "WarriorTreasureChest.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnChestOpened, const AWarriorTreasureChest& /*Chest*/);

/** 던전 상자. 여는 도중에 끊는 일은 여는 능력이 하고, 물건은 게임 모드가 굴린다. 앞(+X)이 여는 쪽이다. */
UCLASS()
class WARRIOR_API AWarriorTreasureChest : public AActor
{
	GENERATED_BODY()

public:
	AWarriorTreasureChest();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditInstanceOnly, Category = "Chest")
	EWarriorDungeonZone Zone = EWarriorDungeonZone::Shallow;

	UPROPERTY(EditInstanceOnly, Category = "Chest", meta = (ClampMin = "1"))
	int32 ItemCount = 1;

	/** 이 거리 안에서 상자 앞쪽에 서야 연다. */
	UPROPERTY(EditDefaultsOnly, Category = "Chest")
	float ReachDistance = 170.f;

	/** 다 열리면 한 번만 알린다. */
	FOnChestOpened OnChestOpened;

	/** 아직 열지 않은 상자 가운데 지금 자리에서 열 수 있는 가장 가까운 것 */
	static AWarriorTreasureChest* FindNearestOpenable(const AActor& Opener);

	bool CanBeOpenedBy(const AActor& Opener) const;

	void BeginOpening(float Seconds);
	void CancelOpening();
	void FinishOpening();

	/** 여는 중일 때만 0보다 크다. */
	float GetOpenProgress() const;

	/** 여는 사람이 서는 자리. 높이는 상자 바닥 */
	FVector GetStandLocation() const;

	/** 여는 사람의 양옆에 번갈아 놓는다. */
	FVector GetDropLocation(int32 Index) const;

private:
	/** 상자 메시에는 충돌이 없다. */
	UPROPERTY(VisibleAnywhere, Category = "Chest")
	TObjectPtr<UBoxComponent> Blocker;

	UPROPERTY(VisibleAnywhere, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** 뚜껑이 도는 축. 뚜껑 메시마다 원점이 달라서 따로 둔다. */
	UPROPERTY(VisibleAnywhere, Category = "Chest")
	TObjectPtr<USceneComponent> LidHinge;

	UPROPERTY(VisibleAnywhere, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> LidMesh;

	/** 어두운 방에서 아직 열지 않은 상자를 알아보게 한다. 열면 꺼진다. */
	UPROPERTY(VisibleAnywhere, Category = "Chest")
	TObjectPtr<UPointLightComponent> UnopenedLight;

	UPROPERTY(EditDefaultsOnly, Category = "Chest")
	float LidOpenDegrees = 100.f;

	/** 상자 가운데에서 여는 사람까지. 여는 모션의 손이 뚜껑 앞에 닿는 거리 */
	UPROPERTY(EditDefaultsOnly, Category = "Chest")
	float StandDistance = 75.f;

	float OpenSeconds = 0.f;
	float OpeningElapsed = 0.f;
	float LidAlpha = 0.f;
	bool bOpening = false;
	bool bOpened = false;
};
