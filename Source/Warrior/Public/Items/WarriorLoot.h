#pragma once

#include "CoreMinimal.h"
#include "Items/WarriorItemTypes.h"
#include "WarriorLoot.generated.h"

/** 등급별 상대 가중치. 합이 0 이하면 일반으로 본다. */
USTRUCT(BlueprintType)
struct FWarriorRarityWeights
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float Common = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float Uncommon = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float Rare = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float Epic = 0.f;
};

namespace WarriorLoot
{
	EWarriorItemRarity RollRarity(const FWarriorRarityWeights& Weights, FRandomStream& Stream);

	/** 확률을 넘기면 풀에서 정의 하나를 골라 등급과 옵션을 굴린다. 같은 시드면 같은 결과다. */
	TOptional<FWarriorItemInstance> RollDrop(float DropChance, const FWarriorRarityWeights& Weights,
		TConstArrayView<FPrimaryAssetId> Pool, TConstArrayView<FWarriorAffixRangeRow> AffixRanges, FRandomStream& Stream);
}
