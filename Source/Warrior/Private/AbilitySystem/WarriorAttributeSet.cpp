// Fill out your copyright notice in the Description page of Project Settings.


#include "AbilitySystem/WarriorAttributeSet.h"
#include "GameplayEffectExtension.h"
#include "WarriorFunctionLibrary.h"
#include "WarriorGameplayTags.h"
#include "Interfaces/PawnUIInterface.h"
#include "Components/UI/PawnUIComponent.h"
#include "Components/UI/HeroUIComponent.h"
#include "Characters/WarriorEnemyCharacter.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/Combat/HeroCombatComponent.h"
#include "Items/Weapons/WarriorHeroWeapon.h"

#include "WarriorDebugHelper.h"

UWarriorAttributeSet::UWarriorAttributeSet()
{
	InitCurrentHealth(1.f);
	InitMaxHealth(1.f);
	InitAttackPower(1.f);
	InitDefensePower(1.f);
	InitMovementSpeed(1.f);
	InitAttackSpeed(1.f);
	InitCurrentMana(0.f);
	InitMaxMana(0.f);
	InitCurrentStamina(0.f);
	InitMaxStamina(0.f);
}

void UWarriorAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetMovementSpeedAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.5f, 1.5f);
	}
	else if (Attribute == GetAttackSpeedAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.5f, 2.f);
	}
	else if (Attribute == GetDefensePowerAttribute())
	{
		NewValue = FMath::Max(NewValue, 0.f);
	}
	else if (Attribute == GetCurrentStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxStamina());
	}
	else if (Attribute == GetCurrentManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxMana());
	}
}

void UWarriorAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxStaminaAttribute() && GetCurrentStamina() > NewValue)
	{
		SetCurrentStamina(NewValue);
	}
	if (Attribute == GetMaxManaAttribute() && GetCurrentMana() > NewValue)
	{
		SetCurrentMana(NewValue);
	}

	if (Attribute != GetMaxHealthAttribute() && Attribute != GetCurrentHealthAttribute())
	{
		return;
	}

	// 장비 GE는 Infinite라 PostGameplayEffectExecute를 거치지 않으므로, 최대 체력이 줄 때 현재 체력을 여기서 맞춘다.
	if (Attribute == GetMaxHealthAttribute() && GetCurrentHealth() > NewValue)
	{
		SetCurrentHealth(FMath::Max(NewValue, 1.f));
	}

	if (!CachedPawnUIInterface.IsValid())
	{
		const UAbilitySystemComponent* OwningASC = GetOwningAbilitySystemComponent();
		CachedPawnUIInterface = TWeakInterfacePtr<IPawnUIInterface>(OwningASC ? OwningASC->GetAvatarActor() : nullptr);
	}
	if (UPawnUIComponent* PawnUIComponent = CachedPawnUIInterface.IsValid() ? CachedPawnUIInterface->GetPawnUIComponent() : nullptr)
	{
		const float MaxHealthValue = GetMaxHealth();
		PawnUIComponent->OnCurrentHealthChanged.Broadcast(MaxHealthValue > 0.f ? GetCurrentHealth() / MaxHealthValue : 0.f);
	}
}

void UWarriorAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	if (!CachedPawnUIInterface.IsValid())
	{
		CachedPawnUIInterface = TWeakInterfacePtr<IPawnUIInterface>(Data.Target.GetAvatarActor());
	}

	checkf(CachedPawnUIInterface.IsValid(), TEXT("%s didn't implement IPawnUIInterface"), *Data.Target.GetAvatarActor()->GetActorNameOrLabel());

	UPawnUIComponent* PawnUIComponent = CachedPawnUIInterface->GetPawnUIComponent();

	checkf(PawnUIComponent, TEXT("Couldn't extract a PawnUIComponent from %s"), *Data.Target.GetAvatarActor()->GetActorNameOrLabel());

	if (Data.EvaluatedData.Attribute == GetCurrentHealthAttribute())
	{
		const float NewCurrentHealth = FMath::Clamp(GetCurrentHealth(), 0.f, GetMaxHealth());
		const float MaxHealthValue = GetMaxHealth();

		SetCurrentHealth(NewCurrentHealth);

		PawnUIComponent->OnCurrentHealthChanged.Broadcast(MaxHealthValue > 0.f ? GetCurrentHealth() / MaxHealthValue : 0.f);
	}

	if (Data.EvaluatedData.Attribute == GetCurrentStaminaAttribute())
	{
		SetCurrentStamina(FMath::Clamp(GetCurrentStamina(), 0.f, GetMaxStamina()));
	}
	if (Data.EvaluatedData.Attribute == GetCurrentManaAttribute())
	{
		SetCurrentMana(FMath::Clamp(GetCurrentMana(), 0.f, GetMaxMana()));
	}

	if (Data.EvaluatedData.Attribute == GetDamageTakenAttribute())
	{
		const float OldHealth = GetCurrentHealth();
		const float DamageDone = GetDamageTaken();
		const float MaxHealthValue = GetMaxHealth();

		const float NewCurrentHealth = FMath::Clamp(OldHealth - DamageDone, 0.f, MaxHealthValue);

		SetCurrentHealth(NewCurrentHealth);




		//TODO::Notify the UI 
		PawnUIComponent->OnCurrentHealthChanged.Broadcast(MaxHealthValue > 0.f ? GetCurrentHealth() / MaxHealthValue : 0.f);


		if (GetCurrentHealth() == 0.f)
		{
			UWarriorFunctionLibrary::AddGameplayTagToActorIfNone(Data.Target.GetAvatarActor(), WarriorGameplayTags::Shared_Status_Dead);

		}
		else if (AWarriorEnemyCharacter* Enemy = Cast<AWarriorEnemyCharacter>(Data.Target.GetAvatarActor()))
		{
			// 방패 돌진도 강공격 유형으로 피해를 준다. 유형이 없는 피해(처형)는 그로기를 쌓지 않는다.
			const TMap<FGameplayTag, float>& Magnitudes = Data.EffectSpec.SetByCallerTagMagnitudes;
			// 무기를 들지 않은 공격자는 무기 데이터의 기본값으로 쌓는다
			FWarriorHeroWeaponData WeaponData;
			if (const AWarriorHeroCharacter* Hero = Cast<AWarriorHeroCharacter>(Data.EffectSpec.GetEffectContext().GetInstigator()))
			{
				if (const AWarriorHeroWeapon* Weapon = Hero->GetHeroCombatComponent()->GetHeroCurrentEquippedWeapon())
				{
					WeaponData = Weapon->HeroWeaponData;
				}
			}
			Enemy->AddGroggy(Magnitudes.Contains(WarriorGameplayTags::Player_SetByCaller_AttackType_Heavy) ? WeaponData.HeavyHitGroggy
				: Magnitudes.Contains(WarriorGameplayTags::Player_SetByCaller_AttackType_Light) ? WeaponData.LightHitGroggy
				: 0.f);
		}
	}
}

