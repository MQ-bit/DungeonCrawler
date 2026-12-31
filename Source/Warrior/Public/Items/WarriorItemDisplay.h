#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"

/** 아이템을 화면과 바닥에 보여 줄 때 쓰는 색과 글자 */
namespace WarriorItemDisplay
{
	WARRIOR_API FLinearColor GetRarityColor(EWarriorItemRarity Rarity);

	/** 일반, 고급, 희귀, 영웅 */
	WARRIOR_API FText GetRarityName(EWarriorItemRarity Rarity);

	WARRIOR_API FText GetStatLabel(const FGameplayTag& StatTag);

	/** 머리, 몸통, 다리, 무기 */
	WARRIOR_API FText GetSlotName(const FGameplayTag& SlotTag);

	/** 정의의 DisplayName. 비어 있으면 정의 ID 이름 */
	WARRIOR_API FText GetItemName(const FWarriorItemInstance& Item);

	/** 무기면 기본 데미지를 먼저 쓰고, 기본 스탯과 옵션을 스탯별로 합쳐 한 줄에 하나씩 쓴다. 속도는 %로 쓴다. 무게는 마지막 줄이다. */
	WARRIOR_API FText DescribeStats(const FWarriorItemInstance& Item);

	/** 입은 장비의 무게 합과 그때의 구르기: "무게 14.5 / 40 (36%) · 보통 구르기" */
	WARRIOR_API FText DescribeEquipLoad(float Weight);
}
