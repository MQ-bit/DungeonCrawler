


#include "AbilitySystem/Abilities/HeroGameplayAbility_TargetLock.h"
#include "AbilitySystem/WarriorTargetLockRules.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Stamina/HeroStaminaComponent.h"
#include "Widgets/WarriorWidgetBase.h"
#include "Controllers/WarriorHeroController.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SizeBox.h"
#include "WarriorFunctionLibrary.h"
#include "WarriorGameplayTags.h"
#include "Kismet/KismetMathLibrary.h"
#include "EnhancedInputSubsystems.h"

#include "WarriorDebugHelper.h"

void UHeroGameplayAbility_TargetLock::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	WarriorTargetLockRules::FView View;
	CurrentLockedActor = GetView(View) ? WarriorTargetLockRules::FindTarget(View) : nullptr;
	if (!CurrentLockedActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	LastSeenTime = GetWorld()->GetTimeSeconds();
	DrawTargetLockWidget();
	SetTargetLockWidgetPosition(true);
	InitTargetLockMovement();
	InitTargetLockMappingContext();

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UHeroGameplayAbility_TargetLock::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	ResetTargetLockMovement();
	ResetTargetLockMappingContext();
	CleanUp();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UHeroGameplayAbility_TargetLock::OnTargetLockTick(float DeltaTime)
{
	AWarriorHeroCharacter* HeroCharacter = GetHeroCharacterFromActorInfo();
	AWarriorHeroController* HeroController = GetHeroControllerFromActorInfo();
	WarriorTargetLockRules::FView View;
	if (!GetView(View) || UWarriorFunctionLibrary::NativeDoesActorHaveTag(HeroCharacter, WarriorGameplayTags::Shared_Status_Dead))
	{
		CancelTargetLockAbility();
		return;
	}

	if (!IsValid(CurrentLockedActor) || UWarriorFunctionLibrary::NativeDoesActorHaveTag(CurrentLockedActor, WarriorGameplayTags::Shared_Status_Dead))
	{
		CurrentLockedActor = WarriorTargetLockRules::FindTargetAfterKill(View);
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const bool bSeen = CurrentLockedActor && View.CanSee(*CurrentLockedActor);
	if (bSeen)
	{
		LastSeenTime = Now;
	}
	if (!CurrentLockedActor || !View.IsInRange(*CurrentLockedActor, WarriorTargetLockRules::KeepDistance) || Now - LastSeenTime > WarriorTargetLockRules::UnseenSeconds)
	{
		CancelTargetLockAbility();
		return;
	}

	SetTargetLockWidgetPosition(bSeen);

	const FRotator ToTarget = UKismetMathLibrary::FindLookAtRotation(HeroCharacter->GetActorLocation(), CurrentLockedActor->GetActorLocation());
	const FRotator ControlRotation = HeroController->GetControlRotation();
	// 멀리서도 가까울 때만큼 내려다보면 적이 화면 위로 밀려난다
	const float LookDown = FMath::GetMappedRangeValueClamped(FVector2f(300.f, 1000.f), FVector2f(TargetLockCameraOffsetDistance, TargetLockFarCameraOffsetDistance),
		FVector::Dist2D(HeroCharacter->GetActorLocation(), CurrentLockedActor->GetActorLocation()));
	const FRotator Remaining = (ToTarget - FRotator(LookDown, 0.f, 0.f) - ControlRotation).GetNormalized();
	const FRotator NewRotation = ControlRotation + Remaining * (1.f - FMath::Exp(-TargetLockRotationInterpSpeed * DeltaTime));
	HeroController->SetControlRotation(FRotator(NewRotation.Pitch, NewRotation.Yaw, 0.f));

	// 전력 질주하는 동안은 이동 컴포넌트가 달리는 쪽으로 몸을 돌린다
	if (!UWarriorFunctionLibrary::NativeDoesActorHaveTag(HeroCharacter, WarriorGameplayTags::Player_Status_Rolling) && !HeroCharacter->GetHeroStaminaComponent()->IsSprinting())
	{
		// 카메라는 부드럽게 뒤따르므로 몸은 카메라가 아니라 적을 바로 향한다
		HeroCharacter->SetActorRotation(FMath::RInterpConstantTo(HeroCharacter->GetActorRotation(), FRotator(0.f, ToTarget.Yaw, 0.f), DeltaTime, BodyTurnSpeed));
	}
}

void UHeroGameplayAbility_TargetLock::SwitchTarget(const FGameplayTag& InSwitchDirectionTag)
{
	WarriorTargetLockRules::FView View;
	if (!IsValid(CurrentLockedActor) || !GetView(View))
	{
		return;
	}
	if (AWarriorEnemyCharacter* Next = WarriorTargetLockRules::FindNextTarget(View, *CurrentLockedActor, InSwitchDirectionTag == WarriorGameplayTags::Player_Event_SwitchTarget_Right))
	{
		CurrentLockedActor = Next;
	}
}

bool UHeroGameplayAbility_TargetLock::GetView(WarriorTargetLockRules::FView& OutView)
{
	const AWarriorHeroController* HeroController = GetHeroControllerFromActorInfo();
	OutView.Hero = GetHeroCharacterFromActorInfo();
	if (!OutView.Hero || !HeroController)
	{
		return false;
	}
	FRotator Rotation;
	HeroController->GetPlayerViewPoint(OutView.Location, Rotation);
	OutView.Yaw = Rotation.Yaw;
	return true;
}

void UHeroGameplayAbility_TargetLock::DrawTargetLockWidget()
{
	if (!DrawnTargetLockWidget)
	{
		if (!TargetLockWidgetClass)
		{
			return;
		}

		AWarriorHeroController* HeroController = GetHeroControllerFromActorInfo();
		if (!HeroController)
		{
			return;
		}

		DrawnTargetLockWidget = CreateWidget<UWarriorWidgetBase>(HeroController, TargetLockWidgetClass);
		if (!DrawnTargetLockWidget)
		{
			return;
		}

		DrawnTargetLockWidget->AddToViewport();
	}
}

void UHeroGameplayAbility_TargetLock::SetTargetLockWidgetPosition(bool bSeen)
{
	AWarriorHeroController* HeroController = GetHeroControllerFromActorInfo();
	if (!DrawnTargetLockWidget || !HeroController)
	{
		return;
	}

	FVector2D ScreenPosition;
	const bool bProjected = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
		HeroController,
		WarriorTargetLockRules::GetAimPoint(*CurrentLockedActor),
		ScreenPosition,
		true
	);

	DrawnTargetLockWidget->SetVisibility(bSeen && bProjected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (!bProjected)
	{
		return;
	}

	if (TargetLockWidgetSize == FVector2D::ZeroVector)
	{
		DrawnTargetLockWidget->WidgetTree->ForEachWidget(
			[this](UWidget* FoundWidget)
			{
				if (USizeBox* FoundSizeBox = Cast<USizeBox>(FoundWidget))
				{
					TargetLockWidgetSize.X = FoundSizeBox->GetWidthOverride();
					TargetLockWidgetSize.Y = FoundSizeBox->GetHeightOverride();
				}
			}
		);
	}

	ScreenPosition -= (TargetLockWidgetSize / 2.f);

	DrawnTargetLockWidget->SetPositionInViewport(ScreenPosition, false);
}

void UHeroGameplayAbility_TargetLock::InitTargetLockMovement()
{
	if (AWarriorHeroCharacter* HeroCharacter = GetHeroCharacterFromActorInfo())
	{
		HeroCharacter->SetWalkSpeedBase(TargetLockMaxWalkSpeed);
	}
}

void UHeroGameplayAbility_TargetLock::InitTargetLockMappingContext()
{
	if (!TargetLockMappingContext)
	{
		return;
	}

	AWarriorHeroController* HeroController = GetHeroControllerFromActorInfo();
	if (!HeroController)
	{
		return;
	}

	const ULocalPlayer* LocalPlayer = HeroController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!Subsystem)
	{
		return;
	}

	Subsystem->AddMappingContext(TargetLockMappingContext, 3);
}

void UHeroGameplayAbility_TargetLock::CancelTargetLockAbility()
{
	CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
}

void UHeroGameplayAbility_TargetLock::CleanUp()
{
	CurrentLockedActor = nullptr;

	if (DrawnTargetLockWidget)
	{
		DrawnTargetLockWidget->RemoveFromParent();
	}

	DrawnTargetLockWidget = nullptr;

	TargetLockWidgetSize = FVector2D::ZeroVector;
}

void UHeroGameplayAbility_TargetLock::ResetTargetLockMovement()
{
	if (AWarriorHeroCharacter* HeroCharacter = GetHeroCharacterFromActorInfo())
	{
		HeroCharacter->ResetWalkSpeedBase();
	}
}

void UHeroGameplayAbility_TargetLock::ResetTargetLockMappingContext()
{
	if (!TargetLockMappingContext)
	{
		return;
	}

	AWarriorHeroController* HeroController = GetHeroControllerFromActorInfo();
	if (!HeroController)
	{
		return;
	}

	const ULocalPlayer* LocalPlayer = HeroController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!Subsystem)
	{
		return;
	}

	Subsystem->RemoveMappingContext(TargetLockMappingContext);
}
