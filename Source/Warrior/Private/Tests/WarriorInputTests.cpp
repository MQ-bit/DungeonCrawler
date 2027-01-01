#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Input/WarriorInputComponent.h"
#include "DataAssets/Input/DataAsset_InputConfig.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"
#include "Tests/WarriorTestAbilities.h"
#include "Tests/WarriorTestInputListener.h"
#include "Tests/WarriorTestRig.h"
#include "WarriorGameplayTags.h"

namespace
{
	TArray<ETriggerEvent> BoundEvents(const UWarriorInputComponent* Input, const UInputAction* Action)
	{
		TArray<ETriggerEvent> Events;
		for (const TUniquePtr<FEnhancedInputActionEventBinding>& Binding : Input->GetActionEventBindings())
		{
			if (Binding->GetAction() == Action)
			{
				Events.Add(Binding->GetTriggerEvent());
			}
		}
		return Events;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInputTriggeredActionBindingTest, "DungeonCrawler.Input.ActionWithTriggersBindsTriggered",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInputTriggeredActionBindingTest::RunTest(const FString& Parameters)
{
	UInputAction* Plain = NewObject<UInputAction>();
	UInputAction* Held = NewObject<UInputAction>();
	Held->Triggers.Add(NewObject<UInputTriggerHold>(Held));

	UDataAsset_InputConfig* Config = NewObject<UDataAsset_InputConfig>();
	FWarriorInputActionConfig& PlainConfig = Config->AbilityInputActions.AddDefaulted_GetRef();
	PlainConfig.InputTag = WarriorGameplayTags::InputTag_Roll;
	PlainConfig.InputAction = Plain;
	FWarriorInputActionConfig& HeldConfig = Config->AbilityInputActions.AddDefaulted_GetRef();
	HeldConfig.InputTag = WarriorGameplayTags::InputTag_HeavyAttack_Axe;
	HeldConfig.InputAction = Held;

	UWarriorInputComponent* Input = NewObject<UWarriorInputComponent>();
	UWarriorTestInputListener* Listener = NewObject<UWarriorTestInputListener>();
	Input->BindAbilityInputAction(Config, Listener, &UWarriorTestInputListener::OnPressed, &UWarriorTestInputListener::OnReleased);

	TestTrue(TEXT("plain action presses on Started"), BoundEvents(Input, Plain) == TArray<ETriggerEvent>({ ETriggerEvent::Started, ETriggerEvent::Completed }));
	TestTrue(TEXT("action with triggers presses on Triggered"), BoundEvents(Input, Held) == TArray<ETriggerEvent>({ ETriggerEvent::Triggered, ETriggerEvent::Completed }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInputLeftClickDrawsTest, "DungeonCrawler.Input.LeftClickDrawsTheWeapon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInputLeftClickDrawsTest::RunTest(const FString& Parameters)
{
	const UInputMappingContext* Default = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/DungeonCrawler/Characters/Hero/Input/IMC_Default.IMC_Default"));
	if (TestNotNull(TEXT("IMC_Default"), Default))
	{
		TestTrue(TEXT("left click draws while the weapon is stowed"), Default->GetMappings().ContainsByPredicate([](const FEnhancedActionKeyMapping& Mapping)
		{
			return Mapping.Key == EKeys::LeftMouseButton && Mapping.Action && Mapping.Action->GetName() == TEXT("IA_EquipAxe");
		}));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInputComboLinkTest, "DungeonCrawler.Input.AttackWaitsForComboLink",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInputComboLinkTest::RunTest(const FString& Parameters)
{
	WarriorTests::FAbilityTestRig Rig;
	const FGameplayTag LightInput = WarriorGameplayTags::InputTag_LightAttack_Axe;
	FGameplayAbilitySpec Spec(UWarriorTestLightAttackAbility::StaticClass());
	Spec.GetDynamicSpecSourceTags().AddTag(LightInput);
	const FGameplayAbilitySpecHandle Handle = Rig.ASC->GiveAbility(Spec);
	const UWarriorTestLightAttackAbility* Attack = Cast<UWarriorTestLightAttackAbility>(Rig.ASC->FindAbilitySpecFromHandle(Handle)->GetPrimaryInstance());
	if (!TestNotNull(TEXT("attack ability instance"), Attack))
	{
		return true;
	}

	Rig.ASC->OnAbilityInputPressed(LightInput);
	TestEqual(TEXT("first press attacks"), Attack->ActivationCount, 1);
	Rig.ASC->OnAbilityInputPressed(LightInput);
	TestEqual(TEXT("press before the link does not cut the swing"), Attack->ActivationCount, 1);
	Rig.ASC->OpenComboLink();
	TestEqual(TEXT("buffered press continues at the link"), Attack->ActivationCount, 2);

	Rig.ASC->OpenComboLink();
	TestEqual(TEXT("no press, no next attack"), Attack->ActivationCount, 2);
	Rig.ASC->OnAbilityInputPressed(LightInput);
	TestEqual(TEXT("press after the link continues at once"), Attack->ActivationCount, 3);

	Rig.ASC->OnAbilityInputPressed(LightInput);
	Rig.ASC->OnAbilityInputReleased(LightInput);
	Rig.World->TimeSeconds += UWarriorAbilitySystemComponent::ComboInputBufferSeconds + 0.1;
	Rig.ASC->OpenComboLink();
	TestEqual(TEXT("a press released too early is forgotten"), Attack->ActivationCount, 3);

	Rig.ASC->OnAbilityInputPressed(LightInput);
	Rig.World->TimeSeconds += UWarriorAbilitySystemComponent::ComboInputBufferSeconds + 0.1;
	Rig.ASC->OpenComboLink();
	TestEqual(TEXT("a button still held is not forgotten"), Attack->ActivationCount, 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInputRollAttackTest, "DungeonCrawler.Input.AttackDuringRollWaitsForLink",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInputRollAttackTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FAbilityTestRig Rig;
	const FGameplayTag LightInput = WarriorGameplayTags::InputTag_LightAttack_Axe;
	FGameplayAbilitySpec Spec(UWarriorTestLightAttackAbility::StaticClass());
	Spec.GetDynamicSpecSourceTags().AddTag(LightInput);
	const FGameplayAbilitySpecHandle Attack = Rig.ASC->GiveAbility(Spec);
	const FGameplayAbilitySpecHandle Roll = Rig.ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestRollAbility::StaticClass()));
	const auto IsActive = [&Rig](FGameplayAbilitySpecHandle Handle) { return Rig.ASC->FindAbilitySpecFromHandle(Handle)->IsActive(); };

	TestTrue(TEXT("rolling"), Rig.ASC->TryActivateAbility(Roll));
	Rig.ASC->OnAbilityInputPressed(LightInput);
	TestTrue(TEXT("the roll is not cut before the link"), IsActive(Roll) && !IsActive(Attack));
	Rig.ASC->OpenComboLink();
	TestTrue(TEXT("the attack takes over at the link"), !IsActive(Roll) && IsActive(Attack));
	TestTrue(TEXT("it is a roll attack"), Rig.ASC->GetMoveAttack() == EWarriorMoveAttack::Roll);

	Rig.ASC->OpenComboLink();
	Rig.ASC->OnAbilityInputPressed(LightInput);
	TestTrue(TEXT("the next one is a plain attack"), IsActive(Attack) && Rig.ASC->GetMoveAttack() == EWarriorMoveAttack::None);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
