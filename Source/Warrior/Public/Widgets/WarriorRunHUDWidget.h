#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WarriorRunHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** 판 HUD: 가방 개수, 출구에서 버티는 진행 막대, 스태미나·마나 막대, 기술 마나 비용, 허리띠 포션 */
UCLASS()
class WARRIOR_API UWarriorRunHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY()
	TObjectPtr<UTextBlock> BagText;

	UPROPERTY()
	TObjectPtr<UVerticalBox> ExtractionGroup;

	UPROPERTY()
	TObjectPtr<UProgressBar> ExtractionBar;

	UPROPERTY()
	TObjectPtr<UProgressBar> StaminaBar;

	UPROPERTY()
	TObjectPtr<UProgressBar> ManaBar;

	/** Q, R 순서. 마나가 모자라면 회색 */
	UPROPERTY()
	TObjectPtr<UTextBlock> SkillCostTexts[2];

	UPROPERTY()
	TObjectPtr<UTextBlock> PotionText;
};
