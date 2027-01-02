#include "Characters/WarriorEnemyCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/Combat/EnemyCombatComponent.h"
#include "Engine/AssetManager.h"
#include "DataAssets/StartUpData/DataAsset_EnemyStartUpData.h"
#include "Components/UI/EnemyUIComponent.h"
#include "Components/WidgetComponent.h"
#include "Widgets/WarriorWidgetBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "WarriorFunctionLibrary.h"
#include "GameModes/WarriorBaseGameMode.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Algo/Count.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "WarriorGameplayTags.h"

#include "WarriorDebugHelper.h"

AWarriorEnemyCharacter::AWarriorEnemyCharacter()
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// 공격 판정이 켜진 동안에만 틱을 돌린다(ToggleBodyCollsionBoxCollision이 켠다)
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;

	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f,180.f,0.f);
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1000.f;

	// 적이 카메라 앞을 지나도 카메라가 주인공 몸속으로 당겨지지 않게 한다
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	EnemyCombatComponent = CreateDefaultSubobject<UEnemyCombatComponent>("EnemyCombatComponent");

	EnemyUIComponent = CreateDefaultSubobject<UEnemyUIComponent>("EnemyUIComponent");

	EnemyHealthWidgetComponent = CreateDefaultSubobject<UWidgetComponent>("EnemyHealthWidgetComponent");
	EnemyHealthWidgetComponent->SetupAttachment(GetMesh());
	// 위젯 기본 충돌은 시야(Visibility)를 막아, 체력 막대가 뒤에 선 적을 가린다
	EnemyHealthWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LeftHandCollisionBox = CreateDefaultSubobject<UBoxComponent>("LeftHandCollisionBox");
	LeftHandCollisionBox->SetupAttachment(GetMesh());
	LeftHandCollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LeftHandCollisionBox->OnComponentBeginOverlap.AddUniqueDynamic(this,&ThisClass::OnBodyCollisionBoxBeginOverlap);

	RightHandCollisionBox = CreateDefaultSubobject<UBoxComponent>("RightHandCollisionBox");
	RightHandCollisionBox->SetupAttachment(GetMesh());
	RightHandCollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RightHandCollisionBox->OnComponentBeginOverlap.AddUniqueDynamic(this,&ThisClass::OnBodyCollisionBoxBeginOverlap);
}

UPawnCombatComponent* AWarriorEnemyCharacter::GetPawnCombatComponent() const
{
	return EnemyCombatComponent;
}

UPawnUIComponent* AWarriorEnemyCharacter::GetPawnUIComponent() const
{
	return EnemyUIComponent;
}

UEnemyUIComponent* AWarriorEnemyCharacter::GetEnemyUIComponent() const
{
	return EnemyUIComponent;
}

void AWarriorEnemyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	WarriorAbilitySystemComponent->RegisterGameplayTagEvent(WarriorGameplayTags::Enemy_Status_Groggy, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ThisClass::OnGroggyTagChanged);
}

void AWarriorEnemyCharacter::AddGroggy(float Amount)
{
	UAbilitySystemComponent* ASC = WarriorAbilitySystemComponent;
	if (Amount <= 0.f || ASC->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Groggy) || ASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead))
	{
		return;
	}

	Groggy += Amount;
	if (Groggy < GroggyMax)
	{
		EnemyUIComponent->OnGroggyChanged.Broadcast(Groggy / GroggyMax);
		return;
	}

	Groggy = 0.f;
	// 그로기 동안에는 공격도 접근도 못 한다. 공격 능력은 Staggered가, 행동 트리는 UnderAttack이 막는다.
	for (const FGameplayTag& Status : { WarriorGameplayTags::Enemy_Status_Groggy.GetTag(), WarriorGameplayTags::Enemy_Status_Staggered.GetTag(), WarriorGameplayTags::Enemy_Status_UnderAttack.GetTag() })
	{
		UWarriorFunctionLibrary::ApplyTimedStatus(*ASC, Status, GroggySeconds);
	}
}

void AWarriorEnemyCharacter::RecoilFromBlock()
{
	if (!BlockedMontage)
	{
		return;
	}

	// 공격 능력이 끝나며 재생 중인 몽타주를 멈추므로 튕김은 그 뒤에 튼다
	const FGameplayTagContainer MeleeAbilityTags(WarriorGameplayTags::Enemy_Ability_Melee);
	WarriorAbilitySystemComponent->CancelAbilities(&MeleeAbilityTags);
	PlayAnimMontage(BlockedMontage);
	for (const FGameplayTag& Status : { WarriorGameplayTags::Enemy_Status_Staggered.GetTag(), WarriorGameplayTags::Enemy_Status_UnderAttack.GetTag() })
	{
		UWarriorFunctionLibrary::ApplyTimedStatus(*WarriorAbilitySystemComponent, Status, BlockedMontage->GetPlayLength());
	}
}

bool AWarriorEnemyCharacter::CanBeExecuted(FName Motion) const
{
	const FWarriorExecutedMotion* Pair = ExecutedMotions.Find(Motion);
	return Pair && Pair->Montage && Pair->DeathMontage
		&& WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Groggy)
		&& !WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead);
}

void AWarriorEnemyCharacter::ReceiveExecution(FName Motion, TFunctionRef<void()> DealDamage)
{
	UAbilitySystemComponent* ASC = WarriorAbilitySystemComponent;
	ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(WarriorGameplayTags::Enemy_Status_Groggy));

	// 피해로 죽으면 사망 능력이 바로 켜지므로, 그 전에 켜 둬야 처형 사망 모션을 고른다
	ExecutedMotion = Motion;
	DealDamage();
	if (ASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead))
	{
		return;
	}
	ExecutedMotion = NAME_None;

	const float Seconds = PlayAnimMontage(ExecutedMotions.FindRef(Motion).Montage);
	if (Seconds > 0.f)
	{
		// 쓰러졌다 일어날 때까지 반격하지 못하게 한다
		UWarriorFunctionLibrary::ApplyTimedStatus(*ASC, WarriorGameplayTags::Enemy_Status_Staggered, Seconds);
		UWarriorFunctionLibrary::ApplyTimedStatus(*ASC, WarriorGameplayTags::Enemy_Status_UnderAttack, Seconds);
	}
}

UAnimMontage* AWarriorEnemyCharacter::GetExecutionDeathMontage() const
{
	return ExecutedMotions.FindRef(ExecutedMotion).DeathMontage;
}

void AWarriorEnemyCharacter::OnGroggyTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	EnemyUIComponent->OnGroggyChanged.Broadcast(NewCount > 0 ? 1.f : 0.f);
}

void AWarriorEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UWarriorWidgetBase* HealthWidget = Cast<UWarriorWidgetBase>(EnemyHealthWidgetComponent->GetUserWidgetObject()))
	{
		HealthWidget->InitEnemyCreatedWidget(this);
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (MeleeLungeStopDistance > 0.f && AnimInstance)
	{
		AnimInstance->OnMontageStarted.AddUniqueDynamic(this, &ThisClass::OnMontageStartedScaleLunge);
	}
}

float AWarriorEnemyCharacter::ComputeMeleeLungeScale(float DistanceToTarget, float StopDistance, float Travel)
{
	if (StopDistance <= 0.f || Travel <= KINDA_SMALL_NUMBER)
	{
		return 1.f;
	}
	return FMath::Clamp((DistanceToTarget - StopDistance) / Travel, 0.f, 1.3f);
}

int32 AWarriorEnemyCharacter::CountSwingWindows(const UAnimMontage* Montage, TSubclassOf<UAnimNotifyState> NotifyClass)
{
	if (!Montage || !NotifyClass)
	{
		return 0;
	}
	return Algo::CountIf(Montage->Notifies, [&NotifyClass](const FAnimNotifyEvent& Event)
	{
		return Event.NotifyStateClass && Event.NotifyStateClass->IsA(NotifyClass);
	});
}

float AWarriorEnemyCharacter::GetSwingDamageShare() const
{
	return 1.f / FMath::Max(1, CountSwingWindows(GetCurrentMontage(), SwingWindowNotify));
}

void AWarriorEnemyCharacter::OnMontageStartedScaleLunge(UAnimMontage* Montage)
{
	const AAIController* AI = Cast<AAIController>(GetController());
	const UBlackboardComponent* Blackboard = AI ? AI->GetBlackboardComponent() : nullptr;
	const AActor* Target = Blackboard ? Cast<AActor>(Blackboard->GetValueAsObject(FName("TargetActor"))) : nullptr;
	const bool bAttacking = WarriorAbilitySystemComponent->GetActivatableAbilities().ContainsByPredicate([](const FGameplayAbilitySpec& Spec)
	{
		return Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasTag(WarriorGameplayTags::Enemy_Ability_Melee);
	});
	if (!Target || !Montage || !bAttacking)
	{
		return;
	}

	// 앞 휘두름도 닿도록 첫 판정이 열리기 전에 간격을 좁히고, 남은 전진은 그때의 거리에 맞춰 다시 정한다
	float CloseInTime = Montage->GetPlayLength();
	for (const FAnimNotifyEvent& Event : Montage->Notifies)
	{
		if (SwingWindowNotify && Event.NotifyStateClass && Event.NotifyStateClass->IsA(SwingWindowNotify))
		{
			CloseInTime = FMath::Min(CloseInTime, Event.GetTriggerTime());
		}
	}
	const TWeakObjectPtr<const AActor> WeakTarget = Target;
	const auto ApplyScale = [this, Montage, WeakTarget](float From, float To)
	{
		if (WeakTarget.IsValid() && GetCurrentMontage() == Montage)
		{
			const float Travel = Montage->ExtractRootMotionFromTrackRange(From, To, FAnimExtractContext()).GetTranslation().Size2D();
			SetAnimRootMotionTranslationScale(ComputeMeleeLungeScale(FVector::Dist2D(GetActorLocation(), WeakTarget->GetActorLocation()), MeleeLungeStopDistance, Travel));
		}
	};
	// PlayMontageAndWait이 몽타주를 튼 직후 배율을 1로 덮어쓰므로 다음 틱에 넣는다. 공격이 끝나면 그 태스크가 1로 되돌린다.
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [ApplyScale, CloseInTime]()
	{
		ApplyScale(0.f, CloseInTime);
	}));
	// shortcut: 재생 속도 1을 가정한다, 공격 몽타주를 다른 속도로 틀게 되면 Montage_GetPlayRate로 나눈다
	GetWorldTimerManager().SetTimer(LungeSecondLegTimer, FTimerDelegate::CreateWeakLambda(this, [ApplyScale, Montage, CloseInTime]()
	{
		ApplyScale(CloseInTime, Montage->GetPlayLength());
	}), FMath::Max(CloseInTime, KINDA_SMALL_NUMBER), false);
}

void AWarriorEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	SweepAttackBox(LeftHandCollisionBox, LeftHandBoxLastLocation);
	SweepAttackBox(RightHandCollisionBox, RightHandBoxLastLocation);
	if (!LeftHandBoxLastLocation.IsSet() && !RightHandBoxLastLocation.IsSet())
	{
		SetActorTickEnabled(false);
	}
}

void AWarriorEnemyCharacter::SweepAttackBox(const UBoxComponent* Box, TOptional<FVector>& LastLocation)
{
	if (Box->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		LastLocation.Reset();
		return;
	}

	// 겹침 검사는 프레임마다 한 자리만 보므로, 빠른 휘두름이 프레임 사이에 목표를 건너뛰지 않게 지난 자리부터 쓸어 본다
	const FVector Now = Box->GetComponentLocation();
	if (LastLocation.IsSet() && !Now.Equals(LastLocation.GetValue(), 1.f))
	{
		TArray<FHitResult> Hits;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyAttackSweep), false, this);
		GetWorld()->SweepMultiByObjectType(Hits, LastLocation.GetValue(), Now, Box->GetComponentQuat(), FCollisionObjectQueryParams(ECC_Pawn), Box->GetCollisionShape(), Params);
		for (const FHitResult& Hit : Hits)
		{
			HitByAttackBox(Hit.GetActor());
		}
	}
	LastLocation = Now;
}

void AWarriorEnemyCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	InitEnemyStartUpData();
}

#if WITH_EDITOR
void AWarriorEnemyCharacter::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(ThisClass,LeftHandCollisionBoxAttachBoneName))
	{
		LeftHandCollisionBox->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,LeftHandCollisionBoxAttachBoneName);
	}

	if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(ThisClass,RightHandCollisionBoxAttachBoneName))
	{
		RightHandCollisionBox->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,RightHandCollisionBoxAttachBoneName);
	}

}
#endif

void AWarriorEnemyCharacter::OnBodyCollisionBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	HitByAttackBox(OtherActor);
}

void AWarriorEnemyCharacter::HitByAttackBox(AActor* OtherActor)
{
	if (APawn* HitPawn = Cast<APawn>(OtherActor))
	{
		if (UWarriorFunctionLibrary::IsTargetPawnHostile(this,HitPawn))
		{
			EnemyCombatComponent->OnHitTargetActor(HitPawn);
		}
	}
}

void AWarriorEnemyCharacter::InitEnemyStartUpData()
{
	if (CharacterStartUpData.IsNull())
	{
		return;
	}

	int32 AbilityApplyLevel = 1;

	if (AWarriorBaseGameMode* BaseGameMode = GetWorld()->GetAuthGameMode<AWarriorBaseGameMode>())
	{
		switch (BaseGameMode->GetCurrentGameDifficulty())
		{
		case EWarriorGameDifficulty::Easy:
			AbilityApplyLevel = 1;
			break;

		case EWarriorGameDifficulty::Normal:
			AbilityApplyLevel = 2;
			break;

		case EWarriorGameDifficulty::Hard:
			AbilityApplyLevel = 3;
			break;

		case EWarriorGameDifficulty::Challenge:
			AbilityApplyLevel = 4;
			break;

		default:
			break;
		}
	}

	UAssetManager::GetStreamableManager().RequestAsyncLoad(
		CharacterStartUpData.ToSoftObjectPath(),
		// 로드가 끝나기 전에 적이 사라질 수 있다(판을 바로 끝내거나 PIE를 멈출 때)
		FStreamableDelegate::CreateWeakLambda(this,

			[this,AbilityApplyLevel]()
			{
				if (UDataAsset_StartUpDataBase* LoadedData = CharacterStartUpData.Get())
				{
					LoadedData->GiveToAbilitySystemComponent(WarriorAbilitySystemComponent,AbilityApplyLevel);
				}
			}
		)
	);
}
