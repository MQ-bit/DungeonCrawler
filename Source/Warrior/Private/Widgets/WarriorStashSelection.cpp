#include "Widgets/WarriorStashSelection.h"
#include "Items/WarriorItemDefinition.h"

namespace WarriorStashSelection
{
	TArray<TOptional<FWarriorItemInstance>> BuildSlotOptions(TConstArrayView<FWarriorItemInstance> StashItems, const FGameplayTag& SlotTag)
	{
		TArray<TOptional<FWarriorItemInstance>> Options;
		Options.AddDefaulted();
		for (const FWarriorItemInstance& Item : StashItems)
		{
			// 정의를 못 찾으면 LoadDefinition이 경고를 남긴다.
			const UWarriorItemDefinition* Definition = UWarriorItemDefinition::LoadDefinition(Item.DefinitionId);
			if (Definition && Definition->SlotTag == SlotTag)
			{
				Options.Emplace(Item);
			}
		}
		return Options;
	}
}
