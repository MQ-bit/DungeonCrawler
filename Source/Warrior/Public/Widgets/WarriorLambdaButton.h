#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "WarriorLambdaButton.generated.h"

/** C++로 짠 화면에서 람다를 바로 묶는 버튼 */
UCLASS(NotBlueprintable, HideDropdown)
class WARRIOR_API UWarriorLambdaButton : public UButton
{
	GENERATED_BODY()

public:
	UWarriorLambdaButton();

	TFunction<void()> OnClickedNative;

private:
	UFUNCTION()
	void HandleClicked();
};
