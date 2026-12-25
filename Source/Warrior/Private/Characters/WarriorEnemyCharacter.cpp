#include "Characters/WarriorEnemyCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/Combat/EnemyCombatComponent.h"
#include "Engine/AssetManager.h"
#include "DataAssets/StartUpData/DataAsset_EnemyStartUpData.h"
#include "Components/UI/EnemyUIComponent.h"
#include "Components/WidgetComponent.h"
#include "Widgets/WarriorWidgetBase.h"
#include "Components/BoxComponent.h"
#include "WarriorFunctionLibrary.h"
#include "GameModes/WarriorBaseGameMode.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "WarriorGameplayTags.h"

#include "WarriorDebugHelper.h"

AWarriorEnemyCharacter::AWarriorEnemyCharacter()
{
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;

	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f,180.f,0.f);
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1000.f;

	EnemyCombatComponent = CreateDefaultSubobject<UEnemyCombatComponent>("EnemyCombatComponent");

	EnemyUIComponent = CreateDefaultSubobject<UEnemyUIComponent>("EnemyUIComponent");

	EnemyHealthWidgetComponent = CreateDefaultSubobject<UWidgetComponent>("EnemyHealthWidgetComponent");
	EnemyHealthWidgetComponent->SetupAttachment(GetMesh());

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

bool AWarriorEnemyCharacter::CanBeExecuted() const
{
	return ExecutedMontage && ExecutedDeathMontage
		&& WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Enemy_Status_Groggy)
		&& !WarriorAbilitySystemComponent->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead);
}

void AWarriorEnemyCharacter::ReceiveExecution(TFunctionRef<void()> DealDamage)
{
	UAbilitySystemComponent* ASC = WarriorAbilitySystemComponent;
	ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(WarriorGameplayTags::Enemy_Status_Groggy));

	// 피해로 죽으면 사망 능력이 바로 켜지므로, 그 전에 켜 둬야 처형 사망 모션을 고른다
	bBeingExecuted = true;
	DealDamage();
	if (ASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead))
	{
		return;
	}
	bBeingExecuted = false;

	const float Seconds = PlayAnimMontage(ExecutedMontage);
	if (Seconds > 0.f)
	{
		// 쓰러졌다 일어날 때까지 반격하지 못하게 한다
		UWarriorFunctionLibrary::ApplyTimedStatus(*ASC, WarriorGameplayTags::Enemy_Status_Staggered, Seconds);
		UWarriorFunctionLibrary::ApplyTimedStatus(*ASC, WarriorGameplayTags::Enemy_Status_UnderAttack, Seconds);
	}
}

UAnimMontage* AWarriorEnemyCharacter::GetExecutionDeathMontage() const
{
	return bBeingExecuted ? ExecutedDeathMontage : nullptr;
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
		FStreamableDelegate::CreateLambda(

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
