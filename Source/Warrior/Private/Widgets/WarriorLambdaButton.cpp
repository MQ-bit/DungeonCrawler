#include "Widgets/WarriorLambdaButton.h"

UWarriorLambdaButton::UWarriorLambdaButton()
{
	// 포커스를 화면 위젯에 남겨야 Tab·Escape로 닫는 처리가 늘 화면에 닿는다.
	InitIsFocusable(false);
	OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
}

void UWarriorLambdaButton::HandleClicked()
{
	if (OnClickedNative)
	{
		OnClickedNative();
	}
}
