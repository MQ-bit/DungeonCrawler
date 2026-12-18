#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameplayEffect.h"

namespace WarriorTests
{
	/** 빈 폰에 ASC와 속성 세트를 붙인 임시 월드 */
	struct FAbilityTestRig
	{
		UWorld* World = nullptr;
		APawn* Pawn = nullptr;
		UWarriorAbilitySystemComponent* ASC = nullptr;

		FAbilityTestRig()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

			Pawn = World->SpawnActor<APawn>();
			ASC = NewObject<UWarriorAbilitySystemComponent>(Pawn);
			ASC->RegisterComponent();
			ASC->InitAbilityActorInfo(Pawn, Pawn);
			ASC->AddSpawnedAttribute(NewObject<UWarriorAttributeSet>(Pawn));
		}

		~FAbilityTestRig()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		FActiveGameplayEffectHandle ApplyInfinite(std::initializer_list<TPair<FGameplayAttribute, float>> Modifiers) const
		{
			UGameplayEffect* Effect = NewObject<UGameplayEffect>(GetTransientPackage());
			Effect->DurationPolicy = EGameplayEffectDurationType::Infinite;
			for (const TPair<FGameplayAttribute, float>& Modifier : Modifiers)
			{
				FGameplayModifierInfo& Info = Effect->Modifiers.AddDefaulted_GetRef();
				Info.Attribute = Modifier.Key;
				Info.ModifierOp = EGameplayModOp::AddBase;
				Info.ModifierMagnitude = FScalableFloat(Modifier.Value);
			}
			return ASC->ApplyGameplayEffectToSelf(Effect, 1.f, ASC->MakeEffectContext());
		}

		float Get(const FGameplayAttribute& Attribute) const { return ASC->GetNumericAttribute(Attribute); }
		void SetBase(const FGameplayAttribute& Attribute, float Value) const { ASC->SetNumericAttributeBase(Attribute, Value); }
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
