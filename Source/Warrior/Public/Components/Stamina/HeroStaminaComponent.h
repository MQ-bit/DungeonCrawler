#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/WarriorEquipLoad.h"
#include "HeroStaminaComponent.generated.h"

class UAbilitySystemComponent;
struct FOnAttributeChangeData;

/** 스태미나 회복과 달리기. 달리기·막기 상태나 무게 단계가 바뀌면 주인공의 걷기 속도를 다시 계산하게 한다. */
UCLASS()
class WARRIOR_API UHeroStaminaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHeroStaminaComponent();

	void SetSprintHeld(bool bHeld);

	/** 누르고 있고, 움직이고, 막기·마시기·공격 중이 아니고, 바닥난 뒤 다시 찬 상태 */
	bool IsSprinting() const;

	/** 마지막 틱의 IsSprinting. 능력 목록을 훑지 않아 애니메이션 스레드에서 읽어도 된다 */
	bool WasSprinting() const { return bWasSprinting; }

	virtual void InitializeComponent() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UAbilitySystemComponent* GetASC() const;
	bool IsSlowed() const;
	void OnStaminaChanged(const FOnAttributeChangeData& Data);

	bool bSprintHeld = false;

	/** 달리다 바닥나면 켜지고 SprintRestartThreshold까지 차면 꺼진다 */
	bool bExhausted = false;

	bool bWasSprinting = false;
	bool bWasSlowed = false;
	EWarriorEquipLoad LastLoad = EWarriorEquipLoad::Light;
	float SecondsSinceSpent = 0.f;
};
