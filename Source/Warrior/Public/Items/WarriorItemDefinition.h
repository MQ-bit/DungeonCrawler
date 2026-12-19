#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "WarriorItemDefinition.generated.h"

class AWarriorHeroWeapon;
class UMaterialInterface;
class USkeletalMesh;
class UStaticMesh;
class UTexture2D;

/** 갑옷 부위 하나. 재질이 비면 메시의 원래 재질을 쓴다. */
USTRUCT(BlueprintType)
struct FWarriorArmorPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armor")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armor")
	TSoftObjectPtr<UMaterialInterface> Material;
};

USTRUCT(BlueprintType)
struct FWarriorArmorPartList
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Armor")
	TArray<FWarriorArmorPart> Parts;
};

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

	/** 주인공의 그 부위 메시 컴포넌트 순서대로 대응한다(몸통: 갑옷, 건틀릿 / 다리: 바지, 장화). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	TArray<FWarriorArmorPart> ArmorParts;

	/** 방패 부위 아이템이 막을 때 보여 줄 메시 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	TSoftObjectPtr<UStaticMesh> ShieldMesh;

	/** 주인공 방패 소켓(MagicShieldSocket) 기준 변환. 방패 메시마다 중심, 크기, 정면 축이 달라서 아이템마다 둔다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	FTransform ShieldMeshTransform;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	bool IsEquippableBy(FGameplayTag ClassTag) const;

	/** 정의를 찾지 못하면 경고를 남기고 nullptr을 돌려준다. */
	static UWarriorItemDefinition* LoadDefinition(const FPrimaryAssetId& Id);
};
