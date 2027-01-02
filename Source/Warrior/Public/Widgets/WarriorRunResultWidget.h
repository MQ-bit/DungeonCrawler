#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorRunResultWidget.generated.h"

class UTextBlock;
class UVerticalBox;

/** 판 결과: 탈출이면 가져온 것, 사망이면 잃은 것 */
UCLASS()
class WARRIOR_API UWarriorRunResultWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(bool bExtracted, TConstArrayView<FWarriorItemInstance> Items, const TMap<EWarriorPotionType, int32>& Potions);

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY()
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY()
	TObjectPtr<UVerticalBox> ItemList;
};
