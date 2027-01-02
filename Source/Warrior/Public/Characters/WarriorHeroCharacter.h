// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/WarriorTargetLockRules.h"
#include "Characters/WarriorBaseCharacter.h"
#include "GameplayTagContainer.h"
#include "WarriorTypes/WarriorEnumTypes.h"
#include "WarriorHeroCharacter.generated.h"

class UBoxComponent;
class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;
class UDataAsset_InputConfig;
struct FInputActionValue;
struct FOnAttributeChangeData;
struct FGameplayEventData;
class UMaterialInterface;
class UAnimMontage;
class UStaticMeshComponent;
class UHeroCombatComponent;
class UHeroUIComponent;
class UHeroEquipmentComponent;
class UHeroInventoryComponent;
class UHeroStaminaComponent;

UCLASS()
class WARRIOR_API AWarriorHeroCharacter : public AWarriorBaseCharacter
{
	GENERATED_BODY()

public:
	AWarriorHeroCharacter();

	virtual void Tick(float DeltaSeconds) override;

	/** 맞아서 밀리는 루트 모션 소스의 이름 */
	static const FName HitPushName;

	/** 몽타주의 루트 모션이 시작점에서 가장 멀리 나가는 수평 거리. 나갔다가 돌아오는 휘두름은 끝 위치만으로는 알 수 없다. */
	static float ComputeMontageReach(const UAnimMontage* Montage);
	//~ Begin IPawnCombatInterface Interface.
	virtual UPawnCombatComponent* GetPawnCombatComponent() const override;
	//~ End IPawnCombatInterface Interface

	//~ End IPawnCombatInterface Interface

	//~ Begin IPawnUIInterface Interface.
	virtual UPawnUIComponent* GetPawnUIComponent() const override;
	virtual UHeroUIComponent* GetHeroUIComponent() const override;
	//~ End IPawnUIInterface Interface

	/** 머리는 투구, 몸통은 갑옷, 팔은 건틀릿, 다리는 바지와 장화. 다른 부위는 빈 배열 */
	TArray<USkeletalMeshComponent*> GetArmorPartComponents(FGameplayTag SlotTag) const;

	FORCEINLINE UStaticMeshComponent* GetShieldMesh() const { return ShieldMesh; }
	FORCEINLINE UBoxComponent* GetShieldCollisionBox() const { return ShieldCollisionBox; }

	/** 누르고 있는 이동 키의 방향. 누르지 않았으면 물러나는 쪽(몸의 뒤) */
	UFUNCTION(BlueprintPure, Category = "Movement")
	FVector GetRollDirection() const;

	bool IsHoldingMoveKey() const { return !GetHeldMoveKey().IsNearlyZero(); }

	/** 지금 막으면 패링이 되는지. 막기를 누른 직후의 짧은 동안만 그렇다. 계속 누르고 있어서 다시 든 막기는 아니다. */
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsInParryWindow() const;

	/** 타겟 락처럼 걷기 속도 기준을 바꾸는 쪽이 부른다. 장비의 이동 속도 배율은 그 위에 곱해진다. */
	void SetWalkSpeedBase(float NewBase);
	void ResetWalkSpeedBase();

	/** 기준 속도 × 장비 배율 × 달리기·막기 배율. 달리기나 막기 상태가 바뀌면 다시 부른다. */
	void RefreshMaxWalkSpeed();

	/** 막기가 유효한 공격마다 부른다. 패링이면 비용 없이 적을 경직시키고 마나를 채운다. */
	EWarriorBlockResult ReceiveBlockedAttack(AActor* Attacker, float StaminaDamage);

	/** 꺼낸 무기를 몸의 손 소켓(AxeRightHandSocket)에 붙인다. 소켓은 Content/Python/bare_body.py가 몸 메시에 만든다. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void AttachWeaponToHand(AActor* Weapon);

	/** 무기를 넣으면 방패는 등에, 꺼내면 왼팔(MagicShieldSocket)에 둔다. */
	UFUNCTION(BlueprintCallable, Category = "Shield")
	void SetShieldOnBack(bool bOnBack);

	/** 방패 아이템의 손 소켓 기준 메시 위치. 등에 있을 때는 ShieldBackOffset을 곱해 쓴다. */
	void SetShieldItemTransform(const FTransform& InItemTransform);

	UPROPERTY(EditDefaultsOnly, Category = "Shield")
	FName ShieldBackBone = TEXT("spine_05");

	/** 손 소켓 기준 방패 자리를 ShieldBackBone 기준으로 옮기는 오프셋. 방패마다 손에 맞춘 ShieldMeshTransform 위에 곱하므로 방패를 갈아도 등에 같은 식으로 업힌다. */
	UPROPERTY(EditDefaultsOnly, Category = "Shield")
	FTransform ShieldBackOffset = FTransform(FRotator(-64.39f, -163.03f, 1.33f), FVector(-17.09f, -18.08f, -13.6f));

	/** 벽을 등져 카메라가 몸에 붙으면 주인공과 장비가 화면을 덮으므로 숨긴다. CameraDistance는 몸 가운데까지의 거리 */
	static bool ShouldHideFromCamera(bool bHiddenNow, float CameraDistance);

	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ToolTip = "적을 고정한 동안 카메라를 더 비키는 거리 (cm, Y는 오른쪽, Z는 위). 붙어 싸울 때 적이 주인공 몸에 가리지 않게 한다"))
	FVector LockedCameraShift = FVector(0.f, 35.f, 25.f);

	UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "0.0", ToolTip = "벽에 막혀 카메라가 몸까지 다가왔을 때 위로 올리는 거리 (cm). 등 대신 머리 너머로 보게 한다"))
	float WallCameraLift = 90.f;

protected:
	virtual void PostInitializeComponents() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void BeginPlay() override;


private:
	/** 구르거나 죽어서 몸이 낮아지면 카메라도 따라 내려간다. 죽으면 더 멀어진다. */
	void UpdateCamera(float DeltaSeconds);

	UPROPERTY(EditDefaultsOnly, Category = "Movement")
	float DefaultWalkSpeedBase = 400.f;

	float CurrentWalkSpeedBase = 400.f;

	FVector2D GetHeldMoveKey() const;
	void LiftCameraNearWall(float DeltaSeconds);
	void SetHiddenFromCamera(bool bHide);
	bool bHiddenFromCamera = false;

	void OnHitReactEvent(const FGameplayEventData* Payload);
	void KnockBack(const AActor& Attacker);

	/** 맞은 뒤 이동이 느려지는 시간(초) */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float HitSlowSeconds = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HitSlowScale = 0.5f;

	/** 맞은 순간 때린 쪽의 반대로 밀리는 거리(cm) */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float HitPushDistance = 25.f;

	bool bHitSlowed = false;
	FTimerHandle HitSlowTimerHandle;

	void ClearHitFlash();

	/** 맞았을 때 부위 메시 위에 잠깐 덮는 재질. 피격 능력의 HitFxSwitch는 숨긴 강의 메시에만 걸린다. */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<UMaterialInterface> HitFlashOverlayMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance", meta = (ClampMin = "0.0"))
	float HitFlashDuration = 0.15f;

	FTimerHandle HitFlashTimerHandle;
	void OnMovementSpeedChanged(const FOnAttributeChangeData& Data);
	void OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount);
	/** 구르기의 앞부분은 맞지 않는다. 길이는 장비 무게가 정한다. 물러나기는 거리만 벌고 그대로 맞는다. */
	void OnRollingTagChanged(const FGameplayTag Tag, int32 NewCount);

	/** 패링 판정용: Player.Status.Blocking이 붙은 월드 시각. 누르고 있어서 저절로 든 막기는 버튼을 누른 시각 */
	float BlockStartTime = -1000.f;

	/** 막는 중에 막기 몽타주 위로 겹쳐 튼다. 막기 몽타주(UpperBodySlot)와 다른 슬롯을 써야 반반 섞이지 않는다. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> BlockHitMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> ParryMontage;

	void PlayBlockReaction(UAnimMontage* Montage) const;

	UFUNCTION()
	void OnMontageStartedLimitLunge(UAnimMontage* Montage);

#pragma region Components

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** 주인공과 든 무기만 비추는 약한 빛 (조명 채널 1) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPointLightComponent> HeroFillLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	UHeroCombatComponent* HeroCombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	UHeroUIComponent* HeroUIComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment", meta = (AllowPrivateAccess = "true"))
	UHeroEquipmentComponent* HeroEquipmentComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	UHeroInventoryComponent* HeroInventoryComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stamina", meta = (AllowPrivateAccess = "true"))
	UHeroStaminaComponent* HeroStaminaComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* HelmetMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* ChestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* GauntletsMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* PantsMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* BootsMesh;

	/** 입은 방패 아이템의 메시. 비어 있으면 아무것도 그리지 않는다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* ShieldMesh;

	/** 방패로 치는 공격의 판정. 크기는 판정을 켤 때 입은 방패 메시에 맞춘다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* ShieldCollisionBox;

	UFUNCTION()
	void OnShieldCollisionBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	FTransform ShieldItemTransform;
	bool bShieldOnBack = true;
	void ApplyShieldPlacement(float MoveSeconds);

#pragma endregion

#pragma region Inputs

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData", meta = (AllowPrivateAccess = "true"))
	UDataAsset_InputConfig* InputConfigDataAsset;

	WarriorTargetLockRules::FFlick SwitchTargetFlick;

	void Input_Move(const FInputActionValue& InputActionValue);
	void Input_Look(const FInputActionValue& InputActionValue);

	void Input_SwitchTargetTriggered(const FInputActionValue& InputActionValue);

	void Input_PickUpPotionStarted(const FInputActionValue& InputActionValue);
	void Input_ToggleInventory(const FInputActionValue& InputActionValue);
	void Input_SprintStarted(const FInputActionValue& InputActionValue);
	void Input_SprintCompleted(const FInputActionValue& InputActionValue);

	void Input_AbilityInputPressed(FGameplayTag InInputTag);
	void Input_AbilityInputReleased(FGameplayTag InInputTag);
#pragma endregion

public:
	FORCEINLINE UHeroCombatComponent* GetHeroCombatComponent() const { return HeroCombatComponent; }
	FORCEINLINE UHeroEquipmentComponent* GetHeroEquipmentComponent() const { return HeroEquipmentComponent; }
	FORCEINLINE UHeroInventoryComponent* GetHeroInventoryComponent() const { return HeroInventoryComponent; }
	FORCEINLINE UHeroStaminaComponent* GetHeroStaminaComponent() const { return HeroStaminaComponent; }
};
