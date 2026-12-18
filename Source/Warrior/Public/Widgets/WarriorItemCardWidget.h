#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WarriorItemCardWidget.generated.h"

class AWarriorItemPickup;
class UTextBlock;

/** 바닥 아이템 카드: 입기, 가방에 넣기, 닫기 */
UCLASS()
class WARRIOR_API UWarriorItemCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(AWarriorItemPickup* InPickup);

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	/** 아이템이 이미 사라졌으면 카드를 닫고 nullptr을 돌려준다. */
	AWarriorItemPickup* GetPickupOrClose();
	void Close();

	TWeakObjectPtr<AWarriorItemPickup> Pickup;

	UPROPERTY()
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatsText;

	UPROPERTY()
	TObjectPtr<UTextBlock> EquippedText;

	UPROPERTY()
	TObjectPtr<UTextBlock> MessageText;
};
