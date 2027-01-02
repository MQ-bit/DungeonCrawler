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

	/** 가방에서 차지하는 칸(가로, 세로) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bag", meta = (ClampMin = 1))
	FIntPoint BagSize = FIntPoint(1, 1);

	/** 가방 칸 비율에 맞춘 그림. 비면 Icon을 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bag")
	TSoftObjectPtr<UTexture2D> BagIcon;

	/** 바닥에 놓였을 때 바닥 지점을 원점으로 한 모델 변환. 메시마다 축, 크기, 중심이 달라서 아이템마다 둔다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FTransform GroundTransform;

	/** 바닥에 놓였을 때 ArmorParts 대신 그릴 메시. 장갑은 원래 메시의 두 짝이 팔 폭만큼 벌어져 있어 따로 둔다. 부위가 하나인 아이템에만 쓰고, 비면 ArmorParts를 그린다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	TSoftObjectPtr<USkeletalMesh> GroundMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (Categories = "Item.Slot"))
	FGameplayTag SlotTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (Categories = "Class"))
	FGameplayTagContainer AllowedClasses;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (Categories = "Stat"))
	TMap<FGameplayTag, float> BaseStats;

	/** 입거나 가방에 넣었을 때의 무게. 합이 구르기, 이동 속도, 달리기 스태미나를 정한다(WarriorEquipLoad). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "0"))
	float Weight = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	float WeaponBaseDamage = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftClassPtr<AWarriorHeroWeapon> WeaponClass;

	/** 방패 칸을 함께 차지하는 무기(대검, 대형 도끼). 끼우면 방패가 벗겨지고, 끼고 있는 동안 방패를 낄 수 없다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	bool bUsesBothHands = false;

	/** 바닥에 놓였을 때 보일 모델. 무기 블루프린트가 붙인 메시는 클래스 기본값에서 읽을 수 없어 따로 둔다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UStaticMesh> WeaponMesh;

	/** 주인공의 그 부위 메시 컴포넌트 순서대로 대응한다(몸통: 갑옷 / 팔: 건틀릿 / 다리: 바지, 장화). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	TArray<FWarriorArmorPart> ArmorParts;

	/** 몸통 아이템을 장갑과 함께 입었을 때 ArmorParts 대신 보일 부위. 소매가 장갑보다 굵은 옷에 쓰고, 비면 ArmorParts를 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armor")
	TArray<FWarriorArmorPart> ArmorPartsWithGloves;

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
