#pragma once

#include "CoreMinimal.h"
#include "Items/WarriorItemTypes.h"

/** 아이템을 화면과 바닥에 보여 줄 때 쓰는 색과 글자 */
namespace WarriorItemDisplay
{
	WARRIOR_API FLinearColor GetRarityColor(EWarriorItemRarity Rarity);
}
