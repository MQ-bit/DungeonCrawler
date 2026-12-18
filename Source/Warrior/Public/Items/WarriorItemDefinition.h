#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WarriorItemDefinition.generated.h"

class AWarriorHeroWeapon;
class USkeletalMesh;
class UTexture2D;

UCLASS(BlueprintType)
class WARRIOR_API UWarriorItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType ItemAssetType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (Categories = "Item.Slot"))
	FGameplayTag SlotTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (Categories = "Class"))
	FGameplayTagContainer AllowedClasses;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (Categories = "Stat"))
	TMap<FGameplayTag, float> BaseStats;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	float WeaponBaseDamage = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftClassPtr<AWarriorHeroWeapon> WeaponClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	TSoftObjectPtr<USkeletalMesh> ArmorMesh;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	bool IsEquippableBy(FGameplayTag ClassTag) const;

	/** 정의를 찾지 못하면 경고를 남기고 nullptr을 돌려준다. */
	static UWarriorItemDefinition* LoadDefinition(const FPrimaryAssetId& Id);
};
