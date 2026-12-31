#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Components/Equipment/HeroEquipmentComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "GameplayEffect.h"
#include "Items/Weapons/WarriorHeroWeapon.h"
#include "TimerManager.h"
#include "WarriorGameplayTags.h"

namespace WarriorTests
{
	/** 타이머 관리자는 한 프레임에 한 번만 돌므로 프레임 번호를 넘기며 돌린다. 효과 만료는 월드 시간으로 판정하므로 함께 넘긴다. */
	inline void AdvanceTimers(UWorld* World, float Seconds, float Step = 0.25f)
	{
		for (float Elapsed = 0.f; Elapsed < Seconds - KINDA_SMALL_NUMBER; Elapsed += Step)
		{
			++GFrameCounter;
			World->TimeSeconds += Step;
			World->GetTimerManager().Tick(Step);
		}
	}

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

	/** 임시 월드에 네이티브 주인공을 스폰한다. 블루프린트와 메시는 없다. */
	struct FHeroTestRig
	{
		UWorld* World = nullptr;
		AWarriorHeroCharacter* Hero = nullptr;

		FHeroTestRig()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);

			// 초기화되지 않은 월드에서는 컴포넌트 초기화가 건너뛰어져 ASC가 속성 세트를 등록하지 않는다
			World->InitializeActorsForPlay(FURL());

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Hero = World->SpawnActor<AWarriorHeroCharacter>(Params);
			Equipment()->SetClassTag(WarriorGameplayTags::Class_Warrior);
		}

		~FHeroTestRig()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		UHeroEquipmentComponent* Equipment() const { return Hero->GetHeroEquipmentComponent(); }
		UHeroCombatComponent* Combat() const { return Hero->GetHeroCombatComponent(); }

		AWarriorHeroWeapon* CarriedWeapon() const
		{
			return Cast<AWarriorHeroWeapon>(Combat()->GetCharacterCarriedWeaponByTag(WarriorGameplayTags::Player_Weapon_Axe));
		}

		int32 WeaponActorCount() const
		{
			int32 Count = 0;
			for (TActorIterator<AWarriorHeroWeapon> It(World); It; ++It)
			{
				++Count;
			}
			return Count;
		}
	};
}

#endif // WITH_DEV_AUTOMATION_TESTS
