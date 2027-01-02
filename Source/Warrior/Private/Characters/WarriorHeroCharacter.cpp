// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/WarriorHeroCharacter.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/MeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "DataAssets/Input/DataAsset_InputConfig.h"
#include "Components/Input/WarriorInputComponent.h"
#include "WarriorGameplayTags.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "AbilitySystem/WarriorStaminaMath.h"
#include "DataAssets/StartUpData/DataAsset_HeroStartUpData.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/UI/HeroUIComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Components/Inventory/HeroInventoryComponent.h"
#include "Components/Stamina/HeroStaminaComponent.h"
#include "Controllers/WarriorHeroController.h"
#include "Dungeon/WarriorTreasureChest.h"
#include "Items/PickUps/WarriorItemPickup.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemGlobals.h"
#include "WarriorFunctionLibrary.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Kismet/KismetSystemLibrary.h"

#include "WarriorDebugHelper.h"


AWarriorHeroCharacter::AWarriorHeroCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = 200.f;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 65.f);
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// 조명을 등지면 등에 멘 방패와 갑옷이 까맣게 뭉개진다. 카메라 쪽에서 주인공만 약하게 비춘다
	HeroFillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("HeroFillLight"));
	HeroFillLight->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	HeroFillLight->SetLightFColor(FColor(255, 178, 126));
	HeroFillLight->SetAttenuationRadius(500.f);
	HeroFillLight->SetCastShadows(false);
	HeroFillLight->SetLightingChannels(false, true, false);
	// 벽에 밀려 카메라가 다가와도 밝기가 튀지 않게 거리 제곱 감쇠를 쓰지 않는다
	HeroFillLight->SetUseInverseSquaredFalloff(false);
	HeroFillLight->SetLightFalloffExponent(1.f);
	HeroFillLight->SetIntensity(0.6f);

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 500.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 400.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;

	HeroCombatComponent = CreateDefaultSubobject<UHeroCombatComponent>(TEXT("HeroCombatComponent"));

	HeroUIComponent = CreateDefaultSubobject<UHeroUIComponent>(TEXT("HeroUIComponent"));

	HeroEquipmentComponent = CreateDefaultSubobject<UHeroEquipmentComponent>(TEXT("HeroEquipmentComponent"));

	HeroInventoryComponent = CreateDefaultSubobject<UHeroInventoryComponent>(TEXT("HeroInventoryComponent"));

	HeroStaminaComponent = CreateDefaultSubobject<UHeroStaminaComponent>(TEXT("HeroStaminaComponent"));

	// 몸은 뼈만 빌려주고 보이는 것은 부위 메시다. 숨긴 채로도 포즈를 계산해야 부위 메시가 따라 움직인다.
	GetMesh()->SetVisibility(false);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	const auto MakeArmorPart = [this](FName Name)
	{
		USkeletalMeshComponent* Part = CreateDefaultSubobject<USkeletalMeshComponent>(Name);
		Part->SetupAttachment(GetMesh());
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	HelmetMesh = MakeArmorPart(TEXT("HelmetMesh"));
	ChestMesh = MakeArmorPart(TEXT("ChestMesh"));
	GauntletsMesh = MakeArmorPart(TEXT("GauntletsMesh"));
	PantsMesh = MakeArmorPart(TEXT("PantsMesh"));
	BootsMesh = MakeArmorPart(TEXT("BootsMesh"));

	ShieldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShieldMesh"));
	// 무기를 넣은 채 시작하므로 방패도 등에서 시작한다
	ShieldMesh->SetupAttachment(GetMesh(), ShieldBackBone);
	ShieldMesh->SetRelativeTransform(ShieldBackOffset);
	ShieldMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ShieldCollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ShieldCollisionBox"));
	ShieldCollisionBox->SetupAttachment(ShieldMesh);
	ShieldCollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShieldCollisionBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnShieldCollisionBoxBeginOverlap);

	for (UMeshComponent* HeroMesh : TInlineComponentArray<UMeshComponent*>(this))
	{
		HeroMesh->SetLightingChannels(true, true, false);
	}
}

void AWarriorHeroCharacter::OnShieldCollisionBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APawn* HitPawn = Cast<APawn>(OtherActor);
	if (HitPawn && UWarriorFunctionLibrary::IsTargetPawnHostile(this, HitPawn))
	{
		HeroCombatComponent->OnHitTargetActor(HitPawn);
	}
}


UPawnCombatComponent* AWarriorHeroCharacter::GetPawnCombatComponent() const
{
	return HeroCombatComponent;
}

UPawnUIComponent* AWarriorHeroCharacter::GetPawnUIComponent() const
{
	return HeroUIComponent;
}

UHeroUIComponent* AWarriorHeroCharacter::GetHeroUIComponent() const
{
	return HeroUIComponent;
}

TArray<USkeletalMeshComponent*> AWarriorHeroCharacter::GetArmorPartComponents(FGameplayTag SlotTag) const
{
	if (SlotTag == WarriorGameplayTags::Item_Slot_Head)
	{
		return { HelmetMesh };
	}
	if (SlotTag == WarriorGameplayTags::Item_Slot_Chest)
	{
		return { ChestMesh };
	}
	if (SlotTag == WarriorGameplayTags::Item_Slot_Hands)
	{
		return { GauntletsMesh };
	}
	if (SlotTag == WarriorGameplayTags::Item_Slot_Legs)
	{
		return { PantsMesh, BootsMesh };
	}
	return {};
}

void AWarriorHeroCharacter::SetWalkSpeedBase(float NewBase)
{
	CurrentWalkSpeedBase = NewBase;
	RefreshMaxWalkSpeed();
}

void AWarriorHeroCharacter::ResetWalkSpeedBase()
{
	SetWalkSpeedBase(DefaultWalkSpeedBase);
}

void AWarriorHeroCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	for (USkeletalMeshComponent* Part : { HelmetMesh, ChestMesh, GauntletsMesh, PantsMesh, BootsMesh })
	{
		Part->SetLeaderPoseComponent(GetMesh());
	}
	WarriorAbilitySystemComponent->GenericGameplayEventCallbacks.FindOrAdd(WarriorGameplayTags::Shared_Event_HitReact)
		.AddUObject(this, &ThisClass::OnHitReactEvent);

	// 시작 장비 GE가 PossessedBy에서 붙으므로 그보다 먼저 묶는다.
	WarriorAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UWarriorAttributeSet::GetMovementSpeedAttribute())
		.AddUObject(this, &ThisClass::OnMovementSpeedChanged);
	WarriorAbilitySystemComponent->RegisterGameplayTagEvent(WarriorGameplayTags::Player_Status_Blocking)
		.AddUObject(this, &ThisClass::OnBlockingTagChanged);
	WarriorAbilitySystemComponent->RegisterGameplayTagEvent(WarriorGameplayTags::Player_Status_Rolling)
		.AddUObject(this, &ThisClass::OnRollingTagChanged);
	ResetWalkSpeedBase();
}

const FName AWarriorHeroCharacter::HitPushName(TEXT("HitPush"));

void AWarriorHeroCharacter::KnockBack(const AActor& Attacker)
{
	// 속도를 주면 마찰 때문에 밀리는 거리가 프레임 속도와 누르고 있는 이동 키에 따라 달라진다
	constexpr float PushSeconds = 0.12f;
	const TSharedPtr<FRootMotionSource_ConstantForce> Push = MakeShared<FRootMotionSource_ConstantForce>();
	Push->InstanceName = HitPushName;
	Push->AccumulateMode = ERootMotionAccumulateMode::Override;
	Push->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Push->Duration = PushSeconds;
	Push->Force = (GetActorLocation() - Attacker.GetActorLocation()).GetSafeNormal2D() * HitPushDistance / PushSeconds;
	Push->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	GetCharacterMovement()->RemoveRootMotionSource(HitPushName);
	GetCharacterMovement()->ApplyRootMotionSource(Push);

	bHitSlowed = true;
	RefreshMaxWalkSpeed();
	GetWorldTimerManager().SetTimer(HitSlowTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bHitSlowed = false;
		RefreshMaxWalkSpeed();
	}), HitSlowSeconds, false);
}

void AWarriorHeroCharacter::OnHitReactEvent(const FGameplayEventData* Payload)
{
	if (const AActor* Attacker = Payload ? Payload->Instigator.Get() : nullptr)
	{
		KnockBack(*Attacker);
	}
	if (!HitFlashOverlayMaterial)
	{
		return;
	}
	for (USkeletalMeshComponent* Part : { HelmetMesh, ChestMesh, GauntletsMesh, PantsMesh, BootsMesh })
	{
		Part->SetOverlayMaterial(HitFlashOverlayMaterial);
	}
	GetWorldTimerManager().SetTimer(HitFlashTimerHandle, this, &ThisClass::ClearHitFlash, HitFlashDuration);
}

void AWarriorHeroCharacter::ClearHitFlash()
{
	for (USkeletalMeshComponent* Part : { HelmetMesh, ChestMesh, GauntletsMesh, PantsMesh, BootsMesh })
	{
		Part->SetOverlayMaterial(nullptr);
	}
}

void AWarriorHeroCharacter::RefreshMaxWalkSpeed()
{
	float Scale = WarriorAbilitySystemComponent->GetNumericAttribute(UWarriorAttributeSet::GetMovementSpeedAttribute())
		* WarriorEquipLoad::GetMoveSpeedScale(HeroCombatComponent->GetEquipLoad());
	const bool bSprinting = HeroStaminaComponent->IsSprinting();
	if (bSprinting)
	{
		Scale *= WarriorStaminaMath::SprintSpeedScale;
	}
	if (WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Blocking)
		|| WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Drinking))
	{
		Scale *= WarriorStaminaMath::BlockingSpeedScale;
	}
	if (bHitSlowed)
	{
		Scale *= HitSlowScale;
	}
	// 적을 고정해도 전력 질주는 제 속도를 낸다
	GetCharacterMovement()->MaxWalkSpeed = (bSprinting ? DefaultWalkSpeedBase : CurrentWalkSpeedBase) * Scale;
}

namespace
{
	constexpr float ParryWindowSeconds = 0.25f;
	constexpr float ParryMana = 15.f;
	constexpr float ParryStaggerSeconds = 1.2f;
	constexpr float ParryGroggy = 50.f;
	constexpr float MinBlockStaminaCost = 5.f;
	constexpr float GuardBreakSeconds = 1.f;

	void SendHitReact(AActor* Target, AActor* Instigator)
	{
		FGameplayEventData Data;
		Data.Instigator = Instigator;
		Data.Target = Target;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Target, WarriorGameplayTags::Shared_Event_HitReact, Data);
	}
}

EWarriorBlockResult AWarriorHeroCharacter::ReceiveBlockedAttack(AActor* Attacker, float StaminaDamage)
{
	UAbilitySystemComponent* ASC = WarriorAbilitySystemComponent;
	const AWarriorHeroWeapon* Weapon = HeroCombatComponent->GetHeroCurrentEquippedWeapon();
	if (IsInParryWindow())
	{
		PlayBlockReaction(Weapon && Weapon->HeroWeaponData.ParryMontage ? Weapon->HeroWeaponData.ParryMontage : ParryMontage);
		const float Mana = ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentManaAttribute()) + ParryMana;
		ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentManaAttribute(),
			FMath::Min(Mana, ASC->GetNumericAttribute(UWarriorAttributeSet::GetMaxManaAttribute())));
		// 투사체는 ASC가 없으므로 쏜 적을 비틀거리게 한다
		AActor* StaggerTarget = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Attacker) ? Attacker : (Attacker ? Attacker->GetInstigator() : nullptr);
		if (UAbilitySystemComponent* AttackerASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(StaggerTarget))
		{
			UWarriorFunctionLibrary::ApplyTimedStatus(*AttackerASC, WarriorGameplayTags::Enemy_Status_Staggered, ParryStaggerSeconds);
			SendHitReact(StaggerTarget, this);
		}
		if (AWarriorEnemyCharacter* Enemy = Cast<AWarriorEnemyCharacter>(StaggerTarget))
		{
			// 피격 반응 능력이 먼저 켜지므로 그 뒤에 재생해야 덮인다
			Enemy->PlayParried();
			Enemy->AddGroggy(ParryGroggy);
		}
		return EWarriorBlockResult::Parried;
	}

	// 방패가 없으면 무기로 막는 것이라 든 무기의 배율만큼 더 든다
	const float Cost = FMath::Max(MinBlockStaminaCost, HeroEquipmentComponent->FindEquippedItem(WarriorGameplayTags::Item_Slot_Shield)
		? StaminaDamage - HeroEquipmentComponent->GetSlotStat(WarriorGameplayTags::Item_Slot_Shield, WarriorGameplayTags::Stat_DefensePower)
		: StaminaDamage * (Weapon ? Weapon->HeroWeaponData.GuardCostScale : 1.f));
	const float Remaining = FMath::Max(0.f, ASC->GetNumericAttribute(UWarriorAttributeSet::GetCurrentStaminaAttribute()) - Cost);
	ASC->SetNumericAttributeBase(UWarriorAttributeSet::GetCurrentStaminaAttribute(), Remaining);
	if (Remaining > 0.f)
	{
		PlayBlockReaction(Weapon && Weapon->HeroWeaponData.GuardHitMontage ? Weapon->HeroWeaponData.GuardHitMontage : BlockHitMontage);
		if (AWarriorEnemyCharacter* Enemy = Cast<AWarriorEnemyCharacter>(Attacker))
		{
			Enemy->RecoilFromBlock();
		}
		return EWarriorBlockResult::Blocked;
	}

	const FGameplayTagContainer BlockAbilityTags(WarriorGameplayTags::Player_Ability_Block);
	ASC->CancelAbilities(&BlockAbilityTags);
	UWarriorFunctionLibrary::ApplyTimedStatus(*ASC, WarriorGameplayTags::Player_Status_GuardBroken, GuardBreakSeconds);
	SendHitReact(this, Attacker);
	return EWarriorBlockResult::GuardBroken;
}

bool AWarriorHeroCharacter::IsInParryWindow() const
{
	return GetWorld()->GetTimeSeconds() - BlockStartTime <= ParryWindowSeconds;
}

void AWarriorHeroCharacter::PlayBlockReaction(UAnimMontage* Montage) const
{
	if (UAnimInstance* AnimInstance = Montage ? GetMesh()->GetAnimInstance() : nullptr)
	{
		// bStopAllMontages를 켜면 막기 몽타주가 끊겨 막기 능력이 끝난다
		AnimInstance->Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, 0.f, false);
	}
}

void AWarriorHeroCharacter::OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	// 걷는 쪽으로 몸이 돌면 옆으로 한 걸음만 가도 방패가 적을 벗어난다. 막는 동안은 카메라가 보는 쪽을 본다
	GetCharacterMovement()->bOrientRotationToMovement = NewCount == 0;
	GetCharacterMovement()->bUseControllerDesiredRotation = NewCount > 0;
	if (NewCount > 0)
	{
		BlockStartTime = GetWorld()->GetTimeSeconds();
	}
}

void AWarriorHeroCharacter::OnRollingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0 && !HeroCombatComponent->IsBackstep())
	{
		UWarriorFunctionLibrary::ApplyTimedStatus(*WarriorAbilitySystemComponent, WarriorGameplayTags::Shared_Status_Invincible,
			WarriorEquipLoad::GetRollInvincibleSeconds(HeroCombatComponent->GetEquipLoad()));
	}
}

void AWarriorHeroCharacter::OnMovementSpeedChanged(const FOnAttributeChangeData& Data)
{
	RefreshMaxWalkSpeed();
}

void AWarriorHeroCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (!CharacterStartUpData.IsNull())
	{
		if (UDataAsset_StartUpDataBase* LoadedData = CharacterStartUpData.LoadSynchronous())
		{	
			// 난이도는 적 레벨로만 반영한다. 주인공 스탯은 장비로 오른다.
			const int32 AbilityApplyLevel = 1;

			LoadedData->GiveToAbilitySystemComponent(WarriorAbilitySystemComponent,AbilityApplyLevel);

			if (const UDataAsset_HeroStartUpData* HeroStartUpData = Cast<UDataAsset_HeroStartUpData>(LoadedData))
			{
				HeroEquipmentComponent->SetClassTag(HeroStartUpData->GetClassTag());
				HeroEquipmentComponent->InitializeLoadout(HeroStartUpData->GetStartingLoadout());
			}
		}
	}
}
void AWarriorHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	checkf(InputConfigDataAsset, TEXT("Forgot to assign a valid data asset as input config"));

	APlayerController* PlayerController = GetController<APlayerController>();
	check(PlayerController);

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	check(LocalPlayer);

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);

	check(Subsystem);

	Subsystem->AddMappingContext(InputConfigDataAsset->DefaultMappingContext, 0);

	UWarriorInputComponent* WarriorInputComponent = CastChecked<UWarriorInputComponent>(PlayerInputComponent);

	WarriorInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Move, ETriggerEvent::Triggered, this, &ThisClass::Input_Move);
	WarriorInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Look, ETriggerEvent::Triggered, this, &ThisClass::Input_Look);

	WarriorInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_SwitchTarget, ETriggerEvent::Triggered, this, &ThisClass::Input_SwitchTargetTriggered);

	WarriorInputComponent->BindNativeInputAction(InputConfigDataAsset,WarriorGameplayTags::InputTag_PickUp_Potion,ETriggerEvent::Started,this,&ThisClass::Input_PickUpPotionStarted);
	WarriorInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Inventory, ETriggerEvent::Started, this, &ThisClass::Input_ToggleInventory);
	WarriorInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Sprint, ETriggerEvent::Started, this, &ThisClass::Input_SprintStarted);
	WarriorInputComponent->BindNativeInputAction(InputConfigDataAsset, WarriorGameplayTags::InputTag_Sprint, ETriggerEvent::Completed, this, &ThisClass::Input_SprintCompleted);
	WarriorInputComponent->BindAbilityInputAction(InputConfigDataAsset, this, &ThisClass::Input_AbilityInputPressed, &ThisClass::Input_AbilityInputReleased);
}

void AWarriorHeroCharacter::LiftCameraNearWall(float DeltaSeconds)
{
	constexpr float LiftSpeed = 8.f;

	const FVector Pivot = CameraBoom->GetComponentLocation() + CameraBoom->TargetOffset;
	const float Wanted = FVector::Dist(CameraBoom->GetUnfixedCameraPosition(), Pivot);
	const float Blocked = Wanted > 0.f ? 1.f - FVector::Dist(FollowCamera->GetComponentLocation(), Pivot) / Wanted : 0.f;
	FVector Location = CameraBoom->GetRelativeLocation();
	Location.Z = FMath::FInterpTo(Location.Z, WallCameraLift * FMath::Clamp(Blocked, 0.f, 1.f), DeltaSeconds, LiftSpeed);
	CameraBoom->SetRelativeLocation(Location);
}

bool AWarriorHeroCharacter::ShouldHideFromCamera(bool bHiddenNow, float CameraDistance)
{
	// 머리나 방패가 화면을 거의 덮는 거리. 경계에서 깜빡이지 않게 나타나는 거리는 더 멀다
	constexpr float HideDistance = 70.f;
	constexpr float ShowDistance = 85.f;
	return CameraDistance < (bHiddenNow ? ShowDistance : HideDistance);
}

void AWarriorHeroCharacter::SetHiddenFromCamera(bool bHide)
{
	bHiddenFromCamera = bHide;
	TArray<AActor*> Actors;
	GetAttachedActors(Actors, true, true);
	Actors.Add(this);
	for (const AActor* Actor : Actors)
	{
		Actor->ForEachComponent<UMeshComponent>(false, [bHide](UMeshComponent* MeshPart) { MeshPart->SetOwnerNoSee(bHide); });
	}
}

void AWarriorHeroCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplyShieldPlacement(0.f);
	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->OnMontageStarted.AddUniqueDynamic(this, &ThisClass::OnMontageStartedLimitLunge);
	}
}

void AWarriorHeroCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateCamera(DeltaSeconds);
	if (WarriorAbilitySystemComponent->TryReactivateHeldAbility())
	{
		// 패링은 버튼을 누른 때부터 잰다. 누르고만 있어도 맞을 때마다 패링 기회가 생기지 않게 한다
		BlockStartTime = WarriorAbilitySystemComponent->GetHeldInputTime();
	}

	const bool bLocked = UWarriorFunctionLibrary::NativeDoesActorHaveTag(this, WarriorGameplayTags::Player_Status_TargetLock);
	const FVector FreeOffset = GetClass()->GetDefaultObject<AWarriorHeroCharacter>()->CameraBoom->SocketOffset;
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, FreeOffset + (bLocked ? LockedCameraShift : FVector::ZeroVector), DeltaSeconds, 5.f);

	LiftCameraNearWall(DeltaSeconds);

	const bool bHide = ShouldHideFromCamera(bHiddenFromCamera, FVector::Dist(FollowCamera->GetComponentLocation(), GetActorLocation()));
	// 숨은 동안 꺼낸 무기도 숨기려고 매번 다시 건다
	if (bHide || bHiddenFromCamera)
	{
		SetHiddenFromCamera(bHide);
	}
}

void AWarriorHeroCharacter::UpdateCamera(float DeltaSeconds)
{
	constexpr float StandingPelvisHeight = 95.f;
	constexpr float RollFollowRatio = 0.85f;
	constexpr float FollowSpeed = 15.f;
	constexpr float DeathArmLength = 320.f;
	constexpr float DeathPullBackSpeed = 2.f;

	const bool bDead = WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead);
	float Drop = 0.f;
	if (bDead || WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Player_Status_Rolling))
	{
		const float PelvisHeight = GetMesh()->GetSocketLocation(TEXT("pelvis")).Z - GetMesh()->GetComponentLocation().Z;
		Drop = FMath::Max(0.f, StandingPelvisHeight - PelvisHeight) * (bDead ? 1.f : RollFollowRatio);
	}
	CameraBoom->TargetOffset.Z = FMath::FInterpTo(CameraBoom->TargetOffset.Z, -Drop, DeltaSeconds, FollowSpeed);
	if (bDead)
	{
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, DeathArmLength, DeltaSeconds, DeathPullBackSpeed);
	}
}

FVector2D AWarriorHeroCharacter::GetHeldMoveKey() const
{
	// 구르기 콜백은 Input_Move보다 먼저 불릴 수 있어 이동 입력 벡터에는 이전 프레임의 방향이 남아 있다
	const APlayerController* PlayerController = GetController<APlayerController>();
	if (const UEnhancedPlayerInput* PlayerInput = PlayerController ? Cast<UEnhancedPlayerInput>(PlayerController->PlayerInput) : nullptr)
	{
		return PlayerInput->GetActionValue(InputConfigDataAsset->FindNativeInputActionByTag(WarriorGameplayTags::InputTag_Move)).Get<FVector2D>();
	}
	return FVector2D::ZeroVector;
}

FVector AWarriorHeroCharacter::GetRollDirection() const
{
	const FVector2D Key = GetHeldMoveKey();
	return Key.IsNearlyZero() ? -GetActorForwardVector() : FRotator(0.f, GetControlRotation().Yaw, 0.f).RotateVector(FVector(Key.Y, Key.X, 0.f)).GetSafeNormal2D();
}

float AWarriorHeroCharacter::ComputeMontageReach(const UAnimMontage* Montage)
{
	float Reach = 0.f;
	for (float Time = 0.1f; Montage && Time < Montage->GetPlayLength() + 0.1f; Time += 0.1f)
	{
		Reach = FMath::Max(Reach, Montage->ExtractRootMotionFromTrackRange(0.f, FMath::Min(Time, Montage->GetPlayLength()), FAnimExtractContext()).GetTranslation().Size2D());
	}
	return Reach;
}

void AWarriorHeroCharacter::OnMontageStartedLimitLunge(UAnimMontage* Montage)
{
	const AWarriorHeroWeapon* Weapon = HeroCombatComponent->GetHeroCurrentEquippedWeapon();
	const float StopDistance = Weapon ? Weapon->HeroWeaponData.AttackStopDistance : 0.f;
	if (StopDistance <= 0.f || !Montage || !WarriorAbilitySystemComponent->IsAttacking())
	{
		return;
	}
	// PlayMontageAndWait이 몽타주를 튼 직후 배율을 1로 덮어쓰므로 다음 틱에 넣는다. 공격이 끝나면 그 태스크가 1로 되돌린다.
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, Montage, StopDistance]()
	{
		if (GetCurrentMontage() != Montage)
		{
			return;
		}
		const float Travel = ComputeMontageReach(Montage);
		float Nearest = StopDistance + Travel;
		for (TActorIterator<AWarriorEnemyCharacter> It(GetWorld()); It; ++It)
		{
			const FVector ToEnemy = It->GetActorLocation() - GetActorLocation();
			// 정면 60도 안의 살아 있는 적만 본다
			if (FVector::DotProduct(ToEnemy.GetSafeNormal2D(), GetActorForwardVector()) > 0.5f
				&& !UWarriorFunctionLibrary::NativeDoesActorHaveTag(*It, WarriorGameplayTags::Shared_Status_Dead))
			{
				Nearest = FMath::Min(Nearest, ToEnemy.Size2D());
			}
		}
		// 멀리 있는 적에게 닿으려고 전진을 늘리지는 않는다
		SetAnimRootMotionTranslationScale(FMath::Min(1.f, AWarriorEnemyCharacter::ComputeMeleeLungeScale(Nearest, StopDistance, Travel)));
	}));
}

void AWarriorHeroCharacter::AttachWeaponToHand(AActor* Weapon)
{
	if (Weapon)
	{
		const bool bWasAttached = Weapon->GetRootComponent()->GetAttachParent() != nullptr;
		const FTransform PreviousWorldTransform = Weapon->GetActorTransform();
		Weapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("AxeRightHandSocket"));
		if (AWarriorHeroWeapon* HeroWeapon = bWasAttached ? Cast<AWarriorHeroWeapon>(Weapon) : nullptr)
		{
			HeroWeapon->BlendAttachFrom(PreviousWorldTransform);
		}
	}
}

void AWarriorHeroCharacter::SetShieldOnBack(bool bOnBack)
{
	// 몽타주가 방패를 먼저 옮긴 뒤 무기 이벤트가 같은 값으로 다시 부른다
	if (bShieldOnBack == bOnBack)
	{
		return;
	}
	constexpr float MoveSeconds = 0.2f;
	bShieldOnBack = bOnBack;
	ApplyShieldPlacement(MoveSeconds);
}

void AWarriorHeroCharacter::SetShieldItemTransform(const FTransform& InItemTransform)
{
	ShieldItemTransform = InItemTransform;
	ApplyShieldPlacement(0.f);
}

void AWarriorHeroCharacter::ApplyShieldPlacement(float MoveSeconds)
{
	const FTransform Previous = ShieldMesh->GetComponentTransform();
	const FTransform Target = bShieldOnBack ? ShieldItemTransform * ShieldBackOffset : ShieldItemTransform;
	ShieldMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, bShieldOnBack ? ShieldBackBone : FName(TEXT("MagicShieldSocket")));
	ShieldMesh->SetRelativeTransform(Target);
	if (MoveSeconds > 0.f)
	{
		ShieldMesh->SetWorldLocationAndRotation(Previous.GetLocation(), Previous.GetRotation());
	}

	// 옮기는 도중에 방패를 갈아 끼우면 옛 방패의 자리로 가지 않게, 바로 놓을 때도 목표를 새로 준다
	FLatentActionInfo Move;
	Move.CallbackTarget = ShieldMesh;
	UKismetSystemLibrary::MoveComponentTo(ShieldMesh, Target.GetLocation(), Target.Rotator(), true, true, MoveSeconds, true, EMoveComponentAction::Move, Move);
}

void AWarriorHeroCharacter::Input_Move(const FInputActionValue& InputActionValue)
{
	if (!Controller)
	{
		return;
	}

	const FVector2D MovementVector = InputActionValue.Get<FVector2D>();

	const FRotator MovementRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);

	if (MovementVector.Y != 0.f)
	{
		const FVector ForwardDirection = MovementRotation.RotateVector(FVector::ForwardVector);

		AddMovementInput(ForwardDirection, MovementVector.Y);
	}

	if (MovementVector.X != 0.f)
	{
		const FVector RightDirection = MovementRotation.RotateVector(FVector::RightVector);

		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AWarriorHeroCharacter::Input_Look(const FInputActionValue& InputActionValue)
{
	const FVector2D LookAxisVector = InputActionValue.Get<FVector2D>();

	if (LookAxisVector.X != 0.f)
	{
		AddControllerYawInput(LookAxisVector.X);
	}

	if (LookAxisVector.Y != 0.f)
	{
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AWarriorHeroCharacter::Input_SwitchTargetTriggered(const FInputActionValue& InputActionValue)
{
	const int32 Side = SwitchTargetFlick.Add(InputActionValue.Get<FVector2D>().X, GetWorld()->GetTimeSeconds());
	if (Side != 0)
	{
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
			this, Side > 0 ? WarriorGameplayTags::Player_Event_SwitchTarget_Right : WarriorGameplayTags::Player_Event_SwitchTarget_Left, FGameplayEventData());
	}
}

void AWarriorHeroCharacter::Input_SprintStarted(const FInputActionValue& InputActionValue)
{
	HeroStaminaComponent->SetSprintHeld(true);
}

void AWarriorHeroCharacter::Input_SprintCompleted(const FInputActionValue& InputActionValue)
{
	HeroStaminaComponent->SetSprintHeld(false);
}

void AWarriorHeroCharacter::Input_PickUpPotionStarted(const FInputActionValue& InputActionValue)
{	
	FGameplayEventData Data;

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		this,
		WarriorGameplayTags::Player_Event_ConsumePotion,
		Data
	);

	AWarriorItemPickup* Pickup = HeroInventoryComponent->FindNearestPickup();
	AWarriorTreasureChest* Chest = AWarriorTreasureChest::FindNearestOpenable(*this);
	// 가방이 꽉 차 줍지 못하는 아이템이 옆에 있어도 상자를 열 수 있게 가까운 쪽을 고른다
	if (Chest && (!Pickup || GetHorizontalDistanceTo(Chest) < GetHorizontalDistanceTo(Pickup)))
	{
		Data.Target = Chest;
		WarriorAbilitySystemComponent->HandleGameplayEvent(WarriorGameplayTags::Player_Event_OpenChest, &Data);
		return;
	}

	AWarriorHeroController* HeroController = GetController<AWarriorHeroController>();
	if (Pickup && HeroController)
	{
		HeroController->OpenItemCard(Pickup);
	}
}

void AWarriorHeroCharacter::Input_ToggleInventory(const FInputActionValue& InputActionValue)
{
	if (AWarriorHeroController* HeroController = GetController<AWarriorHeroController>())
	{
		HeroController->ToggleBag();
	}
}


void AWarriorHeroCharacter::Input_AbilityInputPressed(FGameplayTag InInputTag)
{
	if (!WarriorAbilitySystemComponent)
	{
		return;
	}

	WarriorAbilitySystemComponent->OnAbilityInputPressed(InInputTag);
}

void AWarriorHeroCharacter::Input_AbilityInputReleased(FGameplayTag InInputTag)
{
	if (!WarriorAbilitySystemComponent)
	{
		return;
	}

	WarriorAbilitySystemComponent->OnAbilityInputReleased(InInputTag);
}

