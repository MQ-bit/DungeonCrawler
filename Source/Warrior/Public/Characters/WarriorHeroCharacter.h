// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/WarriorBaseCharacter.h"
#include "GameplayTagContainer.h"
#include "WarriorTypes/WarriorEnumTypes.h"
#include "WarriorHeroCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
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

/** 강의 메시의 소켓 하나를 보이는 Dark Knight 몸으로 옮긴 자리 */
USTRUCT(BlueprintType)
struct FWarriorVisibleAttachPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName Bone;

	/** 강의 소켓 자리를 Bone 기준으로 옮긴 변환 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FTransform Offset;
};

UCLASS()
class WARRIOR_API AWarriorHeroCharacter : public AWarriorBaseCharacter
{
	GENERATED_BODY()

public:
	AWarriorHeroCharacter();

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

	/** 타겟 락처럼 걷기 속도 기준을 바꾸는 쪽이 부른다. 장비의 이동 속도 배율은 그 위에 곱해진다. */
	void SetWalkSpeedBase(float NewBase);
	void ResetWalkSpeedBase();

	/** 기준 속도 × 장비 배율 × 달리기·막기 배율. 달리기나 막기 상태가 바뀌면 다시 부른다. */
	void RefreshMaxWalkSpeed();

	/** 막기가 유효한 공격마다 부른다. 패링이면 비용 없이 적을 경직시키고 마나를 채운다. */
	EWarriorBlockResult ReceiveBlockedAttack(AActor* Attacker, float StaminaDamage);

	/** 꺼낸 무기를 강의 손 소켓(AxeRightHandSocket) 자리에 붙인다. 매핑이 있으면 보이는 손뼈를 따른다. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void AttachWeaponToHand(AActor* Weapon);

	/** Child를 강의 메시 CourseSocket 기준 RelativeTransform 자리에 붙인다. 숨은 강의 메시와 리타깃된 몸은 뼈마다 5~25cm 어긋나서, VisibleAttachPoints에 있는 소켓은 보이는 몸의 뼈에 붙인다. */
	void AttachToVisibleBody(USceneComponent* Child, FName CourseSocket, const FTransform& RelativeTransform) const;

	FORCEINLINE USkeletalMeshComponent* GetAppearanceLeaderMesh() const { return AppearanceLeaderMesh; }

	/** 강의 메시의 소켓·뼈 이름 → 보이는 몸의 뼈와 오프셋. 기본값은 대기 자세에서 잰 값이고, 등 두 곳은 망토와 겹치지 않게 뒤로 뺐다. */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TMap<FName, FWarriorVisibleAttachPoint> VisibleAttachPoints;

	/** 무기를 넣으면 방패는 등에, 꺼내면 왼팔(MagicShieldSocket)에 둔다. */
	UFUNCTION(BlueprintCallable, Category = "Shield")
	void SetShieldOnBack(bool bOnBack);

	/** 방패 아이템의 손 소켓 기준 메시 위치. 등에 있을 때는 ShieldBackOffset을 곱해 쓴다. */
	void SetShieldItemTransform(const FTransform& InItemTransform);

	UPROPERTY(EditDefaultsOnly, Category = "Shield")
	FName ShieldBackBone = TEXT("spine_03");

	/** 손 소켓 기준 방패 자리를 ShieldBackBone 기준으로 옮기는 오프셋. 방패마다 손에 맞춘 ShieldMeshTransform 위에 곱하므로 방패를 갈아도 등에 같은 식으로 업힌다. */
	UPROPERTY(EditDefaultsOnly, Category = "Shield")
	FTransform ShieldBackOffset = FTransform(FRotator(25.43f, -169.94f, 8.94f), FVector(-26.04f, -17.08f, 6.09f));

protected:
	virtual void PostInitializeComponents() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void BeginPlay() override;


private:
	UPROPERTY(EditDefaultsOnly, Category = "Movement")
	float DefaultWalkSpeedBase = 400.f;

	float CurrentWalkSpeedBase = 400.f;

	void OnHitReactEvent(const FGameplayEventData* Payload);
	void ClearHitFlash();

	/** 맞았을 때 부위 메시 위에 잠깐 덮는 재질. 피격 능력의 HitFxSwitch는 숨긴 강의 메시에만 걸린다. */
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<UMaterialInterface> HitFlashOverlayMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance", meta = (ClampMin = "0.0"))
	float HitFlashDuration = 0.15f;

	FTimerHandle HitFlashTimerHandle;
	void OnMovementSpeedChanged(const FOnAttributeChangeData& Data);
	void OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount);

	/** 패링 판정용: Player.Status.Blocking이 붙은 월드 시각 */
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

	/** 숨긴 채 강의 메시의 포즈를 리타깃해 받고, 부위 메시들이 이 포즈를 따른다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* AppearanceLeaderMesh;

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

	FTransform ShieldItemTransform;
	bool bShieldOnBack = true;
	void ApplyShieldPlacement();

#pragma endregion

#pragma region Inputs

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData", meta = (AllowPrivateAccess = "true"))
	UDataAsset_InputConfig* InputConfigDataAsset;

	UPROPERTY()
	FVector2D SwitchDirection = FVector2D::ZeroVector;

	void Input_Move(const FInputActionValue& InputActionValue);
	void Input_Look(const FInputActionValue& InputActionValue);

	void Input_SwitchTargetTriggered(const FInputActionValue& InputActionValue);
	void Input_SwitchTargetCompleted(const FInputActionValue& InputActionValue);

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
