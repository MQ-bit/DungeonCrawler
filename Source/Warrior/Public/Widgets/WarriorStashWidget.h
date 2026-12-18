#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorStashWidget.generated.h"

class UTextBlock;
class UWarriorLambdaButton;
class UWarriorStash;

/** 창고: 부위마다 가져갈 아이템을 고르고, 팔고, 출정한다. */
UCLASS()
class WARRIOR_API UWarriorStashWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

private:
	/** 위젯 포인터는 위젯 트리가 살려 둔다. */
	struct FSlotRow
	{
		FGameplayTag SlotTag;
		TArray<TOptional<FWarriorItemInstance>> Options;
		int32 Index = 0;
		UTextBlock* ItemText = nullptr;
		UWarriorLambdaButton* SellButton = nullptr;
	};

	void RefreshOptions();
	void RefreshRow(FSlotRow& Row) const;
	void Cycle(int32 RowIndex, int32 Step);
	void SellSelected(int32 RowIndex);
	void StartRun();
	UWarriorStash* GetStash() const;

	TArray<FSlotRow> Rows;

	UPROPERTY()
	TObjectPtr<UTextBlock> GoldText;

	UPROPERTY()
	TObjectPtr<UTextBlock> MessageText;
};
