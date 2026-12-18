#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WarriorBagWidget.generated.h"

class UHeroInventoryComponent;
class UTextBlock;
class UVerticalBox;

/** 가방: 위에 입은 장비 네 칸, 아래에 가방 목록 */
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
	UHeroInventoryComponent* GetInventory() const;

	UPROPERTY()
	TObjectPtr<UVerticalBox> EquippedList;

	UPROPERTY()
	TObjectPtr<UVerticalBox> BagList;

	UPROPERTY()
	TObjectPtr<UTextBlock> MessageText;

	FDelegateHandle InventoryChangedHandle;
};
