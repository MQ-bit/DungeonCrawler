#include "AbilitySystem/WarriorTargetLockRules.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "WarriorFunctionLibrary.h"
#include "WarriorGameplayTags.h"

namespace WarriorTargetLockRules
{
	namespace
	{
		constexpr float PickDegrees = 60.f;
		constexpr float SwitchDegrees = 90.f;
		constexpr float DegreesPerMeter = 3.f;
		constexpr float AfterKillDistance = 400.f;
		constexpr float FlickAmount = 8.f;
		constexpr float FlickSeconds = 0.15f;

		template <typename ScoreType>
		AWarriorEnemyCharacter* FindLowest(const FView& View, ScoreType&& Score)
		{
			AWarriorEnemyCharacter* Best = nullptr;
			float BestScore = TNumericLimits<float>::Max();
			for (TActorIterator<AWarriorEnemyCharacter> It(View.Hero->GetWorld()); It; ++It)
			{
				const float EnemyScore = Score(**It);
				if (EnemyScore < BestScore && View.IsInRange(**It, PickDistance)
					&& !UWarriorFunctionLibrary::NativeDoesActorHaveTag(*It, WarriorGameplayTags::Shared_Status_Dead) && View.CanSee(**It))
				{
					Best = *It;
					BestScore = EnemyScore;
				}
			}
			return Best;
		}
	}

	float FView::DegreesFromCenter(const AActor& Target) const
	{
		return FRotator::NormalizeAxis((Target.GetActorLocation() - Location).Rotation().Yaw - Yaw);
	}

	bool FView::CanSee(const AWarriorEnemyCharacter& Target) const
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(TargetLockSight));
		for (const AActor* Actor : { Hero, static_cast<const AActor*>(&Target) })
		{
			TArray<AActor*> Attached;
			Actor->GetAttachedActors(Attached, true, true);
			Params.AddIgnoredActor(Actor);
			Params.AddIgnoredActors(Attached);
		}
		const FVector Head = Target.GetActorLocation() + FVector(0.f, 0.f, Target.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.9f);
		const auto IsClear = [&](const FVector& Point) { return !Hero->GetWorld()->LineTraceTestByChannel(Location, Point, ECC_Visibility, Params); };
		return IsClear(GetAimPoint(Target)) || IsClear(Head);
	}

	bool FView::IsInRange(const AWarriorEnemyCharacter& Target, float MaxDistance) const
	{
		return FVector::DistSquared(Hero->GetActorLocation(), Target.GetActorLocation()) <= FMath::Square(MaxDistance);
	}

	FVector GetAimPoint(const AWarriorEnemyCharacter& Target)
	{
		return Target.GetActorLocation() + FVector(0.f, 0.f, Target.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.35f);
	}

	AWarriorEnemyCharacter* FindTarget(const FView& View)
	{
		return FindLowest(View, [&View](const AWarriorEnemyCharacter& Enemy)
		{
			const float Degrees = FMath::Abs(View.DegreesFromCenter(Enemy));
			const float Meters = FVector::Dist(View.Hero->GetActorLocation(), Enemy.GetActorLocation()) / 100.f;
			return Degrees <= PickDegrees ? Degrees + Meters * DegreesPerMeter : TNumericLimits<float>::Max();
		});
	}

	AWarriorEnemyCharacter* FindTargetAfterKill(const FView& View)
	{
		AWarriorEnemyCharacter* Nearest = FindLowest(View, [&View](const AWarriorEnemyCharacter& Enemy)
		{
			const float Distance = FVector::Dist(View.Hero->GetActorLocation(), Enemy.GetActorLocation());
			return Distance <= AfterKillDistance && FMath::Abs(View.DegreesFromCenter(Enemy)) <= PickDegrees ? Distance : TNumericLimits<float>::Max();
		});
		return Nearest ? Nearest : FindTarget(View);
	}

	AWarriorEnemyCharacter* FindNextTarget(const FView& View, const AWarriorEnemyCharacter& Current, bool bToRight)
	{
		const float CurrentDegrees = View.DegreesFromCenter(Current);
		return FindLowest(View, [&](const AWarriorEnemyCharacter& Enemy)
		{
			const float Degrees = View.DegreesFromCenter(Enemy);
			const float Step = bToRight ? Degrees - CurrentDegrees : CurrentDegrees - Degrees;
			return &Enemy != &Current && Step > 0.f && FMath::Abs(Degrees) <= SwitchDegrees ? Step : TNumericLimits<float>::Max();
		});
	}

	int32 FFlick::Add(float InputX, double Now)
	{
		const double Elapsed = Now - LastTime;
		LastTime = Now;
		if (Elapsed > FlickSeconds)
		{
			Amount = 0.f;
			bCounted = false;
		}
		Amount = Amount * FMath::Exp(-Elapsed / FlickSeconds) + InputX;
		if (bCounted || FMath::Abs(Amount) < FlickAmount)
		{
			return 0;
		}
		bCounted = true;
		return Amount > 0.f ? 1 : -1;
	}
}
