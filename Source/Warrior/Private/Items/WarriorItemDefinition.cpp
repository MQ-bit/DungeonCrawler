#include "Items/WarriorItemDefinition.h"
#include "Engine/AssetManager.h"

const FPrimaryAssetType UWarriorItemDefinition::ItemAssetType(TEXT("WarriorItem"));

FPrimaryAssetId UWarriorItemDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(ItemAssetType, GetFName());
}

bool UWarriorItemDefinition::IsEquippableBy(FGameplayTag ClassTag) const
{
	return AllowedClasses.HasTagExact(ClassTag);
}

UWarriorItemDefinition* UWarriorItemDefinition::LoadDefinition(const FPrimaryAssetId& Id)
{
	const UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
	const FSoftObjectPath Path = AssetManager ? AssetManager->GetPrimaryAssetPath(Id) : FSoftObjectPath();

	// shortcut: 동기 로드, 판 시작 때 장비 몇 개만 불러서 충분. 드롭이 많아지면 비동기로
	UWarriorItemDefinition* Definition = Path.IsValid() ? Cast<UWarriorItemDefinition>(Path.TryLoad()) : nullptr;
	if (!Definition)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item definition not found: %s"), *Id.ToString());
	}
	return Definition;
}
