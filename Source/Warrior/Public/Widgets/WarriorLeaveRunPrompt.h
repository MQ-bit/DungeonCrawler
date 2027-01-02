#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WarriorLeaveRunPrompt.generated.h"

/** 판 도중에 메뉴로 나가거나 게임을 끄려 할 때, 들고 온 장비를 잃는다고 알리고 다시 묻는 창 */
UCLASS()
class WARRIOR_API UWarriorLeaveRunPrompt : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * 판이 진행 중이면 확인 창을 띄우고 참을 돌려준다. 확인을 누르면 이 창이 직접 나가므로, 부른 쪽은 거짓일 때만 나간다.
	 */
	UFUNCTION(BlueprintCallable, Category = "Warrior|UI", meta = (DefaultToSelf = "Asker", ExpandBoolAsExecs = "ReturnValue"))
	static bool AskIfRunInProgress(UUserWidget* Asker, bool bQuitGame);

protected:
	virtual void NativeOnInitialized() override;

private:
	void Leave() const;

	bool bQuitsGame = false;
};
