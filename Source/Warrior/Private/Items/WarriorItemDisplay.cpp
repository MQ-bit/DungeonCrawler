#include "Items/WarriorItemDisplay.h"

namespace WarriorItemDisplay
{
	FLinearColor GetRarityColor(EWarriorItemRarity Rarity)
	{
		switch (Rarity)
		{
		case EWarriorItemRarity::Uncommon: return FLinearColor(0.2f, 0.8f, 0.2f);
		case EWarriorItemRarity::Rare:     return FLinearColor(0.2f, 0.4f, 1.0f);
		case EWarriorItemRarity::Epic:     return FLinearColor(0.6f, 0.2f, 0.9f);
		default:                           return FLinearColor(0.9f, 0.9f, 0.9f);
		}
	}
}
