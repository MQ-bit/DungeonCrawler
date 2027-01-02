#include "Dungeon/WarriorExtractionZone.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/BoxComponent.h"
#include "Controllers/WarriorAIController.h"
#include "EngineUtils.h"
#include "WarriorGameplayTags.h"

AWarriorExtractionZone::AWarriorExtractionZone()
{
	PrimaryActorTick.bCanEverTick = true;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(150.f, 150.f, 100.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->ShapeColor = FColor::Green;
	// 사다리가 달린 BP_ExtractionLadder는 이 선을 숨긴다. 손으로 놓은 출구(DungeonMap)에는 표시가 이것뿐이다
	Box->SetHiddenInGame(false);
}

void AWarriorExtractionZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceHold(DeltaSeconds);
}

void AWarriorExtractionZone::SetZoneActive(bool bActive)
{
	bZoneActive = bActive;
	bCompleted = false;
	HeldSeconds = 0.f;
}

void AWarriorExtractionZone::AdvanceHold(float DeltaSeconds)
{
	if (!bZoneActive || bCompleted)
	{
		return;
	}

	AWarriorHeroCharacter* Hero = FindHero();
	const UAbilitySystemComponent* ASC = Hero ? Hero->GetWarriorAbilitySystemComponent() : nullptr;
	if (!ASC || ASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead) || !IsActorInside(Hero))
	{
		HeldSeconds = 0.f;
		return;
	}

	if (HeldSeconds == 0.f)
	{
		AlertEnemies(*Hero);
	}
	HeldSeconds += DeltaSeconds;
	if (HeldSeconds >= HoldSeconds)
	{
		bCompleted = true;
		OnExtractionCompleted.Broadcast();
	}
}

float AWarriorExtractionZone::GetProgress() const
{
	return bCompleted ? 1.f : FMath::Clamp(HeldSeconds / HoldSeconds, 0.f, 1.f);
}

bool AWarriorExtractionZone::IsActorInside(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Actor->GetActorLocation());
	const FVector Extent = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
}

void AWarriorExtractionZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AWarriorHeroCharacter* Hero = CachedHero.Get())
	{
		if (UAbilitySystemComponent* ASC = Hero->GetWarriorAbilitySystemComponent())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UWarriorAttributeSet::GetCurrentHealthAttribute()).Remove(HealthChangedHandle);
		}
	}
	Super::EndPlay(EndPlayReason);
}

AWarriorHeroCharacter* AWarriorExtractionZone::FindHero()
{
	if (AWarriorHeroCharacter* Hero = CachedHero.Get())
	{
		return Hero;
	}

	// 싱글플레이라 주인공은 하나다.
	for (TActorIterator<AWarriorHeroCharacter> It(GetWorld()); It; ++It)
	{
		CachedHero = *It;
		if (UAbilitySystemComponent* ASC = It->GetWarriorAbilitySystemComponent())
		{
			HealthChangedHandle = ASC->GetGameplayAttributeValueChangeDelegate(UWarriorAttributeSet::GetCurrentHealthAttribute())
				.AddUObject(this, &ThisClass::HandleHeroHealthChanged);
		}
		return *It;
	}
	return nullptr;
}

void AWarriorExtractionZone::AlertEnemies(AWarriorHeroCharacter& Hero) const
{
	for (TActorIterator<AWarriorEnemyCharacter> It(GetWorld()); It; ++It)
	{
		AWarriorAIController* Controller = It->GetController<AWarriorAIController>();
		if (Controller && FVector::Dist2D(It->GetActorLocation(), GetActorLocation()) <= AlertRadius)
		{
			Controller->AcquireTarget(Hero);
		}
	}
}

void AWarriorExtractionZone::HandleHeroHealthChanged(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue < Data.OldValue)
	{
		HeldSeconds = 0.f;
	}
}
