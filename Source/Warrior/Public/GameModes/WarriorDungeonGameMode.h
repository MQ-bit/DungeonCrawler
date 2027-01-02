#pragma once

#include "CoreMinimal.h"
#include "GameModes/WarriorBaseGameMode.h"
#include "GameplayTagContainer.h"
#include "Items/WarriorItemTypes.h"
#include "Items/WarriorLoot.h"
#include "WarriorTypes/WarriorEnumTypes.h"
#include "WarriorDungeonGameMode.generated.h"

class AWarriorEnemyCharacter;
class AWarriorHeroCharacter;
class AWarriorTreasureChest;

UENUM(BlueprintType)
enum class EWarriorRunState : uint8
{
	Preparing,
	InProgress,
	Extracted,
	Died
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnRunStateChanged, EWarriorRunState);

USTRUCT(BlueprintType)
struct FWarriorDungeonLootSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowedTypes = "WarriorItem"))
	TArray<FPrimaryAssetId> ItemPool;

	/** 적 클래스에 없으면 부모 클래스로 거슬러 찾는다. 끝까지 없으면 드롭하지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<TSoftClassPtr<AWarriorEnemyCharacter>, float> DropChanceByEnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<EWarriorDungeonZone, FWarriorRarityWeights> RarityWeightsByZone;

	/** 희귀와 영웅의 비중에 곱한다. 구역 표에서 0인 등급은 난이도를 올려도 나오지 않는다. 없는 난이도는 1이다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<EWarriorGameDifficulty, float> RareWeightScaleByDifficulty;
};

/** 던전 한 판의 진행: 출정, 탈출, 사망, 적 처치 드롭 */
UCLASS()
class WARRIOR_API AWarriorDungeonGameMode : public AWarriorBaseGameMode
{
	GENERATED_BODY()

public:
	AWarriorDungeonGameMode();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loot")
	FWarriorDungeonLootSettings LootSettings;

	/** 켜면 창고를 거치지 않고 기본 도끼만 든 채 바로 판을 시작한다. 데모 맵 같은 확인용 맵에서 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Run")
	bool bStartRunOnBeginPlay = false;

	FOnRunStateChanged OnRunStateChanged;

	EWarriorRunState GetRunState() const { return RunState; }

	/** 던전을 짓는 액터가 있으면 다 지을 때까지 거짓이다. 손으로 만든 맵에서는 늘 참이다. */
	bool IsDungeonReady() const;

	/** 준비 중일 때만 된다. 창고에서 꺼낸 아이템을 입히고, 입지 못한 것은 가방에 넣고, 적을 만들고 출구를 켠다. */
	bool StartRun(TConstArrayView<FGuid> LoadoutItemIds);

	/** 진행 중일 때만 된다. 들고 있는 것을 창고에 넣는다. */
	void ExtractRun();

	/** 탈출이면 가져온 것, 사망이면 잃은 것. 기본 무기는 뺀다. */
	const TArray<FWarriorItemInstance>& GetRunResultItems() const { return RunResultItems; }
	const TMap<EWarriorPotionType, int32>& GetRunResultPotions() const { return RunResultPotions; }

	float GetDropChance(const UClass* EnemyClass) const;
	FWarriorRarityWeights GetRarityWeights(EWarriorDungeonZone Zone, EWarriorGameDifficulty Difficulty) const;

protected:
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;

private:
	AWarriorHeroCharacter* FindHero() const;
	void FinishRun(bool bExtracted);
	void SetRunState(EWarriorRunState NewState);
	void SetZonesActive(bool bActive) const;
	void HandleHeroDeadTagChanged(const FGameplayTag Tag, int32 NewCount);

	UFUNCTION()
	void HandleHeroDestroyed(AActor* DestroyedActor);

	void HandleEnemyKilled(AActor* Enemy, EWarriorDungeonZone Zone, const FVector& Location);
	void HandleChestOpened(const AWarriorTreasureChest& Chest);
	void RollDropAt(float Chance, EWarriorDungeonZone Zone, const FVector& Location);

	EWarriorRunState RunState = EWarriorRunState::Preparing;
	TArray<FWarriorItemInstance> RunResultItems;

	TMap<EWarriorPotionType, int32> RunResultPotions;
	FRandomStream LootStream;
};
