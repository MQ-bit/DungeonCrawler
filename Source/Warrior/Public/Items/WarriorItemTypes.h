#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataTable.h"
#include "UObject/PrimaryAssetId.h"
#include "WarriorItemTypes.generated.h"

UENUM(BlueprintType)
enum class EWarriorPotionType : uint8
{
	Health,
	Mana
};

UENUM(BlueprintType)
enum class EWarriorItemRarity : uint8
{
	Common,
	Uncommon,
	Rare,
	Epic
};

USTRUCT(BlueprintType)
struct FWarriorItemAffix
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, meta = (Categories = "Stat"))
	FGameplayTag StatTag;

	/** 이동 속도와 공격 속도는 비율이다 (0.03 = +3%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame)
	float Value = 0.f;
};

USTRUCT(BlueprintType)
struct FWarriorItemInstance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame)
	FGuid InstanceId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, meta = (AllowedTypes = "WarriorItem"))
	FPrimaryAssetId DefinitionId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame)
	EWarriorItemRarity Rarity = EWarriorItemRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame)
	TArray<FWarriorItemAffix> Affixes;

	bool IsValid() const { return DefinitionId.IsValid(); }
};

USTRUCT(BlueprintType)
struct FWarriorAffixRangeRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (Categories = "Stat"))
	FGameplayTag StatTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float MinValue = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float MaxValue = 0.f;
};
