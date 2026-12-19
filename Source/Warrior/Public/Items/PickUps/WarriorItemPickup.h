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

	/** 레벨에 직접 놓을 때 정한다. 비어 있지 않으면 시작할 때 이 정의와 등급으로 아이템을 굴린다. */
	UPROPERTY(EditInstanceOnly, Category = "Placed Item", meta = (AllowedTypes = "WarriorItem"))
	FPrimaryAssetId PlacedDefinitionId;

	UPROPERTY(EditInstanceOnly, Category = "Placed Item")
	EWarriorItemRarity PlacedRarity = EWarriorItemRarity::Common;

protected:
	virtual void BeginPlay() override;

	virtual void OnPickUpCollisionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

	UFUNCTION()
	void OnPickUpCollisionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
	UPROPERTY(VisibleAnywhere, Category = "Pick UP Interaction")
	TObjectPtr<UStaticMeshComponent> ItemMesh;

	UPROPERTY(VisibleInstanceOnly, Category = "Pick UP Interaction")
	FWarriorItemInstance Item;
};
