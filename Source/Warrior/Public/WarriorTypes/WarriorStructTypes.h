#pragma once

#include "GameplayTagContainer.h"
#include "ScalableFloat.h"
#include "WarriorStructTypes.generated.h"

class UWarriorHeroLinkedAnimLayer;
class UWarriorHeroGameplayAbility;
class UInputMappingContext;
class UAnimMontage;

USTRUCT(BlueprintType)
struct FWarriorHeroAbilitySet
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Categories = "InputTag"))
	FGameplayTag InputTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UWarriorHeroGameplayAbility> AbilityToGrant;

	bool IsValid() const;
};

USTRUCT(BlueprintType)
struct FWarriorHeroSpecialAbilitySet : public FWarriorHeroAbilitySet
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSoftObjectPtr<UMaterialInterface> SoftAbilityIconMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Categories = "Player.Cooldown"))
	FGameplayTag AbilityCooldownTag;
};

USTRUCT(BlueprintType)
struct FWarriorHeroWeaponData
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly)
	TSubclassOf<UWarriorHeroLinkedAnimLayer> WeaponAnimLayerToLink;

	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly)
	UInputMappingContext* WeaponInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (TitleProperty = "InputTag"))
	TArray<FWarriorHeroAbilitySet> DefaultWeaponAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (TitleProperty = "InputTag"))
	TArray<FWarriorHeroSpecialAbilitySet> SpecialWeaponAbilities;

	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly)
	FScalableFloat WeaponBaseDamage;

	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly)
	TSoftObjectPtr<UTexture2D> SoftWeaponIconTexture;

	/** 넣어 둘 때 붙는 소켓이나 뼈. 주인공 골격은 서드파티 에셋이라 소켓을 더하지 않고 뼈 + HolsteredOffset으로 둔다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName HolsteredSocketName = TEXT("AxeBackSocket");

	/** HolsteredSocketName 기준 무기 위치. 꺼내기 몽타주에서 손이 무기를 잡는 순간의 손 소켓 위치와 같아야 바꿔 쥘 때 튀지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FTransform HolsteredOffset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> EquipMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> UnequipMontage;

	/** 약공격과 강공격에서 아이템의 기본 피해에 곱한다. 같은 무기를 방패와 함께 들 때와 방패 없이 들 때의 세기를 가른다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float DamageScale = 1.f;

	/** 이 무기의 약공격·강공격 한 대가 적에게 쌓는 그로기. 적의 GroggyMax는 100이다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float LightHitGroggy = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float HeavyHitGroggy = 40.f;

	/** 이 무기로 막는 자세. 비어 있으면 막기 능력의 기본 몽타주(방패)를 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> GuardMontage;

	/** 이 무기로 막았을 때와 패링했을 때의 반응. 비어 있으면 주인공의 기본 반응을 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> GuardHitMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> ParryMontage;

	/** 방패 없이 이 무기로 막을 때 스태미나 피해에 곱한다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float GuardCostScale = 1.5f;

	/** 이 무기를 들고 구르는 동작(장비 무게 보통). 비어 있으면 구르기 능력의 기본 몽타주를 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> RollMontage;

	/** 장비가 가벼울 때와 무거울 때의 구르기. 비어 있으면 RollMontage를 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> LightRollMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> HeavyRollMontage;

	/** 이 무기의 처형 동작. 비어 있으면 처형 능력의 기본 몽타주를 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> ExecuteMontage;

	/** ExecuteMontage의 짝 모션이 만들어진 두 캐릭터 사이 거리. 0이면 처형 능력의 PairDistance를 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float ExecutePairDistance = 0.f;

	/** 처형 때 적을 주인공의 오른쪽으로 옮기는 거리. 찌르는 칼이 몸 가운데를 지나게 맞춘다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float ExecutePairSideOffset = 0.f;

	/** 공격의 전진이 앞에 있는 적과 이 거리를 남기고 멈춘다. 0이면 몽타주대로 나아간다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float AttackStopDistance = 0.f;

	/** 전력 질주 중에 누른 약공격. 비어 있으면 평소의 약공격이 나간다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> SprintAttackMontage;

	/** 구르는 동안 누른 약공격. 구르기 몽타주의 이음 지점에서 나간다. 비어 있으면 평소의 약공격이 나간다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> RollAttackMontage;

	/** Q 무기 기술. 방패를 든 데이터에는 비워 둔다. 그때 Q는 방패 돌진이다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> SkillMontage;

	/** 무기 기술 한 대에 무기 피해를 곱하는 값 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float SkillDamageScale = 1.7f;

	/** 여러 번 때리는 기술. 한 대의 그로기와 히트스톱이 강공격이 아니라 약공격만큼이다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bSkillIsFlurry = false;
};