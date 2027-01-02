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

/** 처형 하나의 주인공 쪽 */
USTRUCT(BlueprintType)
struct FWarriorExecution
{
	GENERATED_BODY()

	/** 적의 ExecutedMotions에서 짝을 찾는 이름. 한 무기 안에서 겹치지 않아야 한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FName Motion;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> Montage;

	/** 시작할 때 적을 세우는 자리. 주인공 정면과 오른쪽으로 떨어진 거리다. 닿는 자리에 맞춰 모션마다 다르다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0"))
	float PairDistance = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float PairSideOffset = 0.f;
};

/** 처형 하나의 당하는 쪽. 둘 다 있어야 그 처형을 당한다. */
USTRUCT(BlueprintType)
struct FWarriorExecutedMotion
{
	GENERATED_BODY()

	/** 살아남을 때 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> Montage;

	/** 죽을 때 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> DeathMontage;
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

	/** 이 무기가 몸에 박히는 소리. 맞은 몸의 재질 소리와 겹쳐 난다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<USoundBase> HitSound;

	/** 같은 소리를 무거운 무기일수록 낮게 튼다 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0.1"))
	float HitSoundPitch = 1.f;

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

	/** 이동 키 없이 구르기를 눌렀을 때 뒤로 물러나는 동작. 비어 있으면 한손 무기의 동작을 쓴다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> BackstepMontage;

	/** 이 무기의 처형들. 적에게 짝 모션이 있는 것 가운데 무작위로 하나를 쓴다. 비어 있으면 이 무기로는 처형하지 않는다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TArray<FWarriorExecution> Executions;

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