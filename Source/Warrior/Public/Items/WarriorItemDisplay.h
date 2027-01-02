#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"

/** 아이템 스탯 한 줄과, 견준 장비와의 차이 */
struct FWarriorStatLine
{
	FText Text;
	/** "▲ 3"이나 "▼ 5%". 같거나 견줄 장비가 없으면 비어 있다. */
	FText Change;
	/** 차이가 이로운 쪽인지. 무게는 가벼운 쪽이 이롭다. */
	bool bBetter = false;
};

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

	/** DescribeStats의 줄들에 Against와의 차이를 붙인다. Against에만 있는 스탯은 0으로 적는다. */
	WARRIOR_API TArray<FWarriorStatLine> GetStatLines(const FWarriorItemInstance& Item, const FWarriorItemInstance* Against = nullptr);

	/** 든 것의 무게 합과 단계: "무게 25.5 / 60 (42%) · 보통 · 이동 -5%" */
	WARRIOR_API FText DescribeEquipLoad(float Weight);
}
