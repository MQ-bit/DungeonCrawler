#pragma once

#include "CoreMinimal.h"

class AWarriorHeroCharacter;

/** 첫 판에 한 줄씩 띄우는 목표와 조작 안내. 해 보면 다음 줄로 넘어간다. */
struct WARRIOR_API FWarriorControlHints
{
	/** 무기 꺼내기는 할 때까지 기다린다. 나머지는 장비에 따라 못 하는 것도 있어 이만큼 지나면 넘어간다. */
	static constexpr float StepSeconds = 20.f;
	static constexpr float GoalSeconds = 8.f;

	void Update(const AWarriorHeroCharacter& Hero, float DeltaSeconds);

	/** 끝났으면 비어 있다. */
	FText GetText() const;
	bool IsFinished() const;

private:
	int32 Step = 0;
	float ShownSeconds = 0.f;
};
