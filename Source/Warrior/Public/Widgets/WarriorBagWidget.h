#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WarriorBagWidget.generated.h"

class UHeroInventoryComponent;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;

/** 가방: 왼쪽에 입은 장비 다섯 칸, 가운데 가방 칸, 오른쪽에 고른 아이템의 설명과 할 수 있는 일 */
UCLASS()
class WARRIOR_API UWarriorBagWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void Rebuild();
	void Select(const FGuid& ItemId);
	UHeroInventoryComponent* GetInventory() const;

	/** 머리·몸통·다리, 무기·방패 */
	UPROPERTY()
	TObjectPtr<UVerticalBox> EquippedColumns[2];

	UPROPERTY()
	TObjectPtr<UUniformGridPanel> BagGrid;

	UPROPERTY()
	TObjectPtr<UVerticalBox> Details;

	UPROPERTY()
	TObjectPtr<UTextBlock> MessageText;

	FGuid SelectedId;

	FDelegateHandle InventoryChangedHandle;
};
