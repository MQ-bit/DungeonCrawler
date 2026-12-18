#pragma once

#include "CoreMinimal.h"
#include "Items/PickUps/WarriorPickUpBase.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorItemPickup.generated.h"

class UStaticMeshComponent;

/** 바닥에 떨어진 아이템 하나. 겹친 주인공에게 가까이 있다고 알리고, 줍기는 주인공 쪽에서 한다. */
UCLASS()
class WARRIOR_API AWarriorItemPickup : public AWarriorPickUpBase
{
	GENERATED_BODY()

public:
	AWarriorItemPickup();

	static AWarriorItemPickup* SpawnPickup(UWorld* World, const FWarriorItemInstance& Item, const FVector& Location);

	/** 바닥 구슬을 등급 색으로 칠한다. */
	void SetItem(const FWarriorItemInstance& InItem);

	const FWarriorItemInstance& GetItem() const { return Item; }

protected:
	virtual void OnPickUpCollisionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

	UFUNCTION()
	void OnPickUpCollisionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	UPROPERTY(VisibleAnywhere, Category = "Pick UP Interaction")
	TObjectPtr<UStaticMeshComponent> ItemMesh;

	UPROPERTY(VisibleInstanceOnly, Category = "Pick UP Interaction")
	FWarriorItemInstance Item;
};
