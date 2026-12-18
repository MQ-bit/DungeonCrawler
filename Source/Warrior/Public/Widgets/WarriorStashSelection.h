#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"

namespace WarriorStashSelection
{
	/** 첫 칸은 빈 값이다(방어구는 없음, 무기는 기본 도끼). 그다음 그 부위의 창고 아이템을 창고 순서대로 둔다. 정의를 찾지 못한 아이템은 건너뛴다. */
	WARRIOR_API TArray<TOptional<FWarriorItemInstance>> BuildSlotOptions(TConstArrayView<FWarriorItemInstance> StashItems, const FGameplayTag& SlotTag);
}
