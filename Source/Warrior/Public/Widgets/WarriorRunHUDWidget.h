#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/WarriorControlHints.h"
#include "WarriorRunHUDWidget.generated.h"

class AWarriorHeroCharacter;
class UHeroGameplayAbility_Skill;
class UImage;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/** 판 HUD: 첫 판 조작 안내, 가방 개수, 출구에서 버티거나 상자를 여는 진행 막대, 상자 열기 안내, 스태미나·마나 막대, 기술 마나 비용, 허리띠 포션 */
UCLASS()
class WARRIOR_API UWarriorRunHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** 넣어 둔 무기도 무기 칸에 보인다. 블루프린트는 꺼낼 때만 그림을 넣고 넣을 때 지운다. */
	void RefreshWeaponIcon(const AWarriorHeroCharacter& Hero);

	/** 어둠 속에 있으면 참이다. */
	bool UpdateDarkness();

	/** 위쪽 가운데. 남은 시간과 어둠까지의 거리 */
	UPROPERTY()
	TObjectPtr<UTextBlock> DarknessText;

	UPROPERTY()
	TObjectPtr<UVerticalBox> ProgressGroup;

	UPROPERTY()
	TObjectPtr<UTextBlock> ProgressLabel;

	UPROPERTY()
	TObjectPtr<UProgressBar> ProgressBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> ChestPrompt;

	/** 안내를 이미 본 세이브에서는 비어 있다. */
	TOptional<FWarriorControlHints> ControlHints;

	UPROPERTY()
	TObjectPtr<UTextBlock> ControlHintText;

	UPROPERTY()
	TObjectPtr<UProgressBar> StaminaBar;

	UPROPERTY()
	TObjectPtr<UProgressBar> ManaBar;

	/** Q, R 순서. 마나가 모자라면 붉은색 */
	UPROPERTY()
	TObjectPtr<UTextBlock> SkillCostTexts[2];

	/** 아이콘 칸에 마지막으로 알린 기술. Q, R 순서 */
	TWeakObjectPtr<const UHeroGameplayAbility_Skill> ShownSkills[2];

	/** 가방 칸과 무게 */
	UPROPERTY()
	TObjectPtr<UTextBlock> BeltText;

	/** 체력, 마나 순서. 없으면 흐리게 */
	UPROPERTY()
	TObjectPtr<UTextBlock> PotionTexts[2];

	UPROPERTY()
	TObjectPtr<UImage> PotionIcons[2];

	/** 무기 칸에 마지막으로 알린 무기와 그때 꺼내 들고 있었는지 */
	TPair<FGuid, bool> ShownWeapon;
};
