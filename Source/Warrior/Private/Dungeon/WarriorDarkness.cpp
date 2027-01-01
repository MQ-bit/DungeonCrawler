#include "Dungeon/WarriorDarkness.h"
#include "AbilitySystem/GE_DarknessDamage.h"
#include "AbilitySystem/WarriorAbilitySystemComponent.h"
#include "AbilitySystem/WarriorAttributeSet.h"
#include "Characters/WarriorHeroCharacter.h"
#include "Components/PostProcessComponent.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "WarriorGameplayTags.h"

namespace
{
	constexpr float DamageInterval = 1.f;

	UTexture2D* MakeDistanceTexture(const FWarriorDungeonDistance& Distance)
	{
		const FIntPoint Size = FWarriorDungeonDistance::GetSize();
		const TConstArrayView<float> Texels = Distance.GetTexels();
		UTexture2D* Texture = UTexture2D::CreateTransient(Size.X, Size.Y, PF_R32_FLOAT, NAME_None,
			MakeArrayView(reinterpret_cast<const uint8*>(Texels.GetData()), Texels.NumBytes()));
		Texture->SRGB = false;
		Texture->Filter = TF_Bilinear;
		Texture->AddressX = TA_Clamp;
		Texture->AddressY = TA_Clamp;
		Texture->UpdateResource();
		return Texture;
	}
}

AWarriorDarkness::AWarriorDarkness()
{
	PrimaryActorTick.bCanEverTick = true;

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	SetRootComponent(PostProcess);
	PostProcess->bUnbound = true;

	const auto AddStage = [this](float Wait, float Ratio, float Damage)
	{
		FWarriorDarknessStage& Stage = Stages.AddDefaulted_GetRef();
		Stage.WaitSeconds = Wait;
		Stage.SafeRatio = Ratio;
		Stage.DamagePercent = Damage;
	};
	AddStage(150.f, 0.75f, 2.f);
	AddStage(30.f, 0.5f, 3.f);
	AddStage(30.f, 0.25f, 5.f);
	AddStage(30.f, 0.f, 8.f);
}

void AWarriorDarkness::Init(const FWarriorDungeonLayout& Layout, const FVector& Exit)
{
	Distance = FWarriorDungeonDistance(Layout, Exit);
	if (Material && Distance.IsValid())
	{
		DistanceTexture = MakeDistanceTexture(Distance);
		const FVector2D Origin = FWarriorDungeonDistance::GetOrigin();
		const FIntPoint Size = FWarriorDungeonDistance::GetSize() * FWarriorDungeonDistance::TexelSize;
		MaterialInstance = UMaterialInstanceDynamic::Create(Material, this);
		MaterialInstance->SetTextureParameterValue(TEXT("Distance"), DistanceTexture);
		MaterialInstance->SetVectorParameterValue(TEXT("Origin"), FLinearColor(Origin.X, Origin.Y, 0.f));
		MaterialInstance->SetVectorParameterValue(TEXT("Size"), FLinearColor(Size.X, Size.Y, 0.f));
		UpdateMaterial();
		PostProcess->Settings.AddBlendable(MaterialInstance, 1.f);
	}
}

void AWarriorDarkness::Begin()
{
	Elapsed = 0.f;
	SinceDamage = 0.f;
	bRunning = Distance.IsValid() && !Stages.IsEmpty();
}

void AWarriorDarkness::Stop()
{
	bRunning = false;
}

void AWarriorDarkness::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Advance(DeltaSeconds);
}

void AWarriorDarkness::Advance(float DeltaSeconds)
{
	if (!bRunning)
	{
		return;
	}
	Elapsed += DeltaSeconds;
	SinceDamage += DeltaSeconds;
	if (SinceDamage >= DamageInterval)
	{
		SinceDamage = FMath::Fmod(SinceDamage, DamageInterval);
		DamageHero();
	}
	UpdateMaterial();
}

FWarriorDarknessState AWarriorDarkness::GetState() const
{
	FWarriorDarknessState State;
	// 가장 먼 칸도 시작할 때는 어둠 밖이어야 한다
	State.SafeMeters = Distance.GetFarthestMeters() + 5.f;
	float Left = Elapsed;
	for (const FWarriorDarknessStage& Stage : Stages)
	{
		State.DamagePercent = Stage.DamagePercent;
		if (Left < Stage.WaitSeconds)
		{
			State.SecondsLeft = Stage.WaitSeconds - Left;
			return State;
		}
		Left -= Stage.WaitSeconds;

		const float Target = FMath::Max(MinSafeMeters, Distance.GetFarthestMeters() * Stage.SafeRatio);
		if (Left < Stage.AdvanceSeconds)
		{
			State.SafeMeters = FMath::Lerp(State.SafeMeters, Target, Left / Stage.AdvanceSeconds);
			State.SecondsLeft = Stage.AdvanceSeconds - Left;
			State.bAdvancing = true;
			return State;
		}
		Left -= Stage.AdvanceSeconds;
		State.SafeMeters = Target;
	}
	State.bFinished = true;
	return State;
}

float AWarriorDarkness::GetMetersToDark(const FVector& Location) const
{
	return GetState().SafeMeters - Distance.GetMeters(Location);
}

void AWarriorDarkness::DamageHero()
{
	// 싱글플레이라 주인공은 하나다.
	const TActorIterator<AWarriorHeroCharacter> Hero(GetWorld());
	if (!Hero || GetMetersToDark(Hero->GetActorLocation()) >= 0.f)
	{
		return;
	}
	UAbilitySystemComponent* ASC = Hero->GetWarriorAbilitySystemComponent();
	if (ASC->HasMatchingGameplayTag(WarriorGameplayTags::Shared_Status_Dead))
	{
		return;
	}
	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(UGE_DarknessDamage::StaticClass(), 1.f, ASC->MakeEffectContext());
	Spec.Data->SetSetByCallerMagnitude(WarriorGameplayTags::Shared_SetByCaller_BaseDamage,
		ASC->GetNumericAttribute(UWarriorAttributeSet::GetMaxHealthAttribute()) * GetState().DamagePercent / 100.f);
	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
}

void AWarriorDarkness::UpdateMaterial() const
{
	if (MaterialInstance)
	{
		MaterialInstance->SetScalarParameterValue(TEXT("SafeMeters"), GetState().SafeMeters);
	}
}
