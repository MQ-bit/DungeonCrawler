#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "WarriorBagWidget.generated.h"

class UCanvasPanel;
class UHeroInventoryComponent;
class UHorizontalBox;
class UImage;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;
class UWarriorLambdaButton;
struct FWarriorItemInstance;

/** 가방 화면에서 끌고 있는 아이템. 입은 장비면 WornSlot이 있다. */
UCLASS()
class WARRIOR_API UWarriorItemDragOperation : public UDragDropOperation
{
	GENERATED_BODY()

public:
	FGuid ItemId;
	FIntPoint BagSize = FIntPoint(1, 1);
	FGameplayTag WornSlot;

	/** 끄는 동안 흐리게 해 둔 원래 칸 */
	TWeakObjectPtr<UWidget> SourceButton;
};

/** 가방: 왼쪽에 입은 장비 다섯 칸, 가운데 격자 가방, 오른쪽에 고른 아이템의 설명과 할 수 있는 일. 끌어서 옮기고 입고 버린다. */
UCLASS()
class WARRIOR_API UWarriorBagWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
	void Rebuild();
	void Select(const FGuid& ItemId);
	void EquipItem(const FGuid& ItemId);
	void UnequipItem(const FGameplayTag& SlotTag, TOptional<FIntPoint> Cell = {});
	void DropItem(const FGuid& ItemId);

	/** 눌렀다 떼면 고르고, 누른 채 움직이면 끈다. */
	void MakeDraggable(UWarriorLambdaButton& Button, const FWarriorItemInstance& Item, const FGameplayTag& WornSlot = FGameplayTag());

	/** 아이템 가운데를 커서에 맞췄을 때 왼쪽 위 칸. 격자 밖이면 비어 있다. */
	TOptional<FIntPoint> FindDropCell(const FVector2D& ScreenPosition, const FIntPoint& Size) const;
	void ClearDropHint();
	void EndDrag(UDragDropOperation* Operation);
	UHeroInventoryComponent* GetInventory() const;

	/** 머리·몸통·다리, 무기·방패 */
	UPROPERTY()
	TObjectPtr<UVerticalBox> EquippedColumns[2];

	UPROPERTY()
	TObjectPtr<UWidget> PanelArea;

	UPROPERTY()
	TObjectPtr<UHorizontalBox> Doll;

	UPROPERTY()
	TObjectPtr<UTextBlock> EquipLoadText;

	UPROPERTY()
	TObjectPtr<UUniformGridPanel> BagGrid;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> BagItemLayer;

	UPROPERTY()
	TObjectPtr<UImage> DropPreview;

	UPROPERTY()
	TObjectPtr<UVerticalBox> Details;

	UPROPERTY()
	TObjectPtr<UTextBlock> MessageText;

	FGuid SelectedId;

	FDelegateHandle InventoryChangedHandle;
};
