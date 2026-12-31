#pragma once

#include "CoreMinimal.h"
#include "Characters/WarriorBaseCharacter.h"
#include "GameplayTagContainer.h"
#include "WarriorEnemyCharacter.generated.h"

class UEnemyCombatComponent;
class UEnemyUIComponent;
class UWidgetComponent;
class UBoxComponent;
class UAnimMontage;
class UAnimNotifyState;
/**
 * 
 */
UCLASS()
class WARRIOR_API AWarriorEnemyCharacter : public AWarriorBaseCharacter
{
	GENERATED_BODY()

public:
	AWarriorEnemyCharacter();

	//~ Begin IPawnCombatInterface Interface.
	virtual UPawnCombatComponent* GetPawnCombatComponent() const override;
	//~ End IPawnCombatInterface Interface

	//~ Begin IPawnUIInterface Interface.
	virtual UPawnUIComponent* GetPawnUIComponent() const override;
	virtual UEnemyUIComponent* GetEnemyUIComponent() const override;
	//~ End IPawnUIInterface Interface

	/** 그로기를 쌓는다. GroggyMax에 닿으면 GroggySeconds 동안 Enemy.Status.Groggy가 되고 게이지는 비워진다. 그로기 중이거나 죽었으면 쌓이지 않는다. */
	void AddGroggy(float Amount);

	/** 패링당해 크게 휘청인다. ParriedMontage가 비어 있으면 일반 피격 반응만 남는다. */
	void PlayParried() { PlayAnimMontage(ParriedMontage); }

	/** 방패 돌진에 맞아 밀려난다. KnockedBackMontage가 비어 있으면 일반 피격 반응만 남는다. */
	void PlayKnockedBack() { PlayAnimMontage(KnockedBackMontage); }

	/** 막기에 튕겨 난다. 하던 근접 공격이 끊기고 BlockedMontage 동안 다시 공격하지 못한다. BlockedMontage가 비어 있으면 아무 일도 없다. */
	void RecoilFromBlock();

	bool RecoilsWhenBlocked() const { return BlockedMontage != nullptr; }

	/** 그로기 중이고 처형 짝 모션이 둘 다 있을 때만 참. 짝 모션이 없는 적은 그로기 동안 피해만 더 받는다. bBothHands면 양손 무기용 한 벌을 본다. */
	bool CanBeExecuted(bool bBothHands = false) const;

	/** 처형당한다. 그로기를 끝내고 DealDamage를 부른 뒤, 살아남았으면 ExecutedMontage를 재생한다. 죽으면 사망 능력이 GetExecutionDeathMontage를 재생한다. */
	void ReceiveExecution(TFunctionRef<void()> DealDamage, bool bBothHands = false);

	/** 처형으로 죽는 중이면 그 사망 모션, 아니면 null. 사망 능력이 평소 사망 모션 대신 재생한다. */
	UFUNCTION(BlueprintPure, Category = "Groggy")
	UAnimMontage* GetExecutionDeathMontage() const;

	/** 근접 공격 몽타주의 전진 거리(Travel)에 곱할 배율. 공격이 끝났을 때 목표와 StopDistance만큼 떨어져 서게 한다. 목표가 그보다 가까우면 0(제자리)이고, 멀어도 1.3배까지만 늘린다. StopDistance나 Travel이 0 이하면 1. */
	static float ComputeMeleeLungeScale(float DistanceToTarget, float StopDistance, float Travel);

	/** Montage에 NotifyClass 구간이 몇 개 있는지. 타격 판정 구간 하나가 휘두름 하나다. */
	static int32 CountSwingWindows(const UAnimMontage* Montage, TSubclassOf<UAnimNotifyState> NotifyClass);

	/** 재생 중인 공격에서 휘두름 한 번이 맡는 몫(1 / 휘두름 수). SwingWindowNotify가 비었거나 구간이 하나 이하면 1. */
	float GetSwingDamageShare() const;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	//~ Begin APawn Interface.
	virtual void PossessedBy(AController* NewController) override;
	//~ End APawn Interface

#if WITH_EDITOR
	//~ Begin UObject Interface.
	virtual void PostEditChangeProperty( struct FPropertyChangedEvent& PropertyChangedEvent) override;
	//~ End UObject Interface
#endif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	UEnemyCombatComponent* EnemyCombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	UBoxComponent* LeftHandCollisionBox;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	FName LeftHandCollisionBoxAttachBoneName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	UBoxComponent* RightHandCollisionBox;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	FName RightHandCollisionBoxAttachBoneName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	UEnemyUIComponent* EnemyUIComponent;

	/** 주인공이 이 적의 근접 공격을 막을 때 드는 스태미나(방패 방어력만큼 덜 든다) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	float BlockStaminaDamage = 20.f;

	/** 근접 공격이 끝났을 때 목표와 벌려 둘 거리. 공격 몽타주의 전진을 여기에 맞춰 줄이거나 늘린다. 0이면 몽타주 그대로 움직인다. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0"))
	float MeleeLungeStopDistance = 0.f;

	/** 타격 판정 구간으로 쓰는 노티파이. 넣으면 한 공격의 피해와 막기 스태미나 피해를 휘두름 수로 나눈다. 비우면 휘두름마다 전부 준다. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSubclassOf<UAnimNotifyState> SwingWindowNotify;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	UWidgetComponent* EnemyHealthWidgetComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Groggy", meta = (ClampMin = "1"))
	float GroggyMax = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Groggy", meta = (ClampMin = "0"))
	float GroggySeconds = 4.f;

	/** 패링당했을 때의 휘청임 */
	UPROPERTY(EditDefaultsOnly, Category = "Stagger")
	TObjectPtr<UAnimMontage> ParriedMontage;

	/** 방패 돌진에 맞았을 때의 휘청임 */
	UPROPERTY(EditDefaultsOnly, Category = "Stagger")
	TObjectPtr<UAnimMontage> KnockedBackMontage;

	/** 근접 공격이 막혔을 때의 튕김. 비우면(거인처럼 무거운 적) 막혀도 공격을 끝까지 이어 간다. */
	UPROPERTY(EditDefaultsOnly, Category = "Stagger")
	TObjectPtr<UAnimMontage> BlockedMontage;

	/** 처형당하고 살아남을 때의 짝 모션 */
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	TObjectPtr<UAnimMontage> ExecutedMontage;

	/** 처형당해 죽을 때의 짝 모션 */
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	TObjectPtr<UAnimMontage> ExecutedDeathMontage;

	/** 양손 무기에 처형당할 때의 한 벌. 둘 다 있어야 양손 무기로 처형할 수 있다. */
	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	TObjectPtr<UAnimMontage> BothHandsExecutedMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Groggy")
	TObjectPtr<UAnimMontage> BothHandsExecutedDeathMontage;

	UFUNCTION()
	virtual void OnBodyCollisionBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	void InitEnemyStartUpData();
	void HitByAttackBox(AActor* OtherActor);
	void SweepAttackBox(const UBoxComponent* Box, TOptional<FVector>& LastLocation);

	UFUNCTION()
	void OnMontageStartedScaleLunge(UAnimMontage* Montage);

	FTimerHandle LungeSecondLegTimer;

	TOptional<FVector> LeftHandBoxLastLocation;
	TOptional<FVector> RightHandBoxLastLocation;

	void OnGroggyTagChanged(const FGameplayTag Tag, int32 NewCount);

	float Groggy = 0.f;

	bool bBeingExecuted = false;

	bool bExecutedWithBothHands = false;

public:
	FORCEINLINE UEnemyCombatComponent* GetEnemyCombatComponent() const { return EnemyCombatComponent;}
	FORCEINLINE UBoxComponent* GetLeftHandCollisionBox() const {return LeftHandCollisionBox;}
	FORCEINLINE UBoxComponent* GetRightHandCollisionBox() const {return RightHandCollisionBox;}
	FORCEINLINE float GetBlockStaminaDamage() const { return BlockStaminaDamage; }

};