#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorStashWidget.generated.h"

class USizeBox;
class UTextBlock;
class UWarriorLambdaButton;
class UWarriorStash;

/** 창고: 부위마다 가져갈 아이템을 고르고, 팔고, 포션을 사고, 출정한다. */
UCLASS()
class WARRIOR_API UWarriorStashWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** 위젯 포인터는 위젯 트리가 살려 둔다. */
	struct FSlotRow
	{
		FGameplayTag SlotTag;
		TArray<TOptional<FWarriorItemInstance>> Options;
		int32 Index = 0;
		USizeBox* IconBox = nullptr;
		UTextBlock* ItemText = nullptr;
		UTextBlock* StatsText = nullptr;
		UWarriorLambdaButton* SellButton = nullptr;
		/** 팔기를 한 번 눌러 되묻는 중. 되돌릴 수 없어서 두 번 눌러야 팔린다. */
		bool bAskingToSell = false;
	};

	void RefreshOptions();
	void RefreshRow(FSlotRow& Row) const;
	void Cycle(int32 RowIndex, int32 Step);
	void SellSelected(int32 RowIndex);
	void BuyPotion(EWarriorPotionType Type);
	void RefreshPotions() const;
	void StartRun();
	UWarriorStash* GetStash() const;

	TArray<FSlotRow> Rows;

	UPROPERTY()
	TObjectPtr<UTextBlock> GoldText;

	UPROPERTY()
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY()
	TObjectPtr<UWarriorLambdaButton> StartButton;

	/** 체력, 마나 순서 */
	UPROPERTY()
	TObjectPtr<UTextBlock> PotionTexts[2];

	UPROPERTY()
	TObjectPtr<UWarriorLambdaButton> PotionBuyButtons[2];
};
