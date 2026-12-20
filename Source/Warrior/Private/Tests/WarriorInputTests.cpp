#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Input/WarriorInputComponent.h"
#include "DataAssets/Input/DataAsset_InputConfig.h"
#include "InputAction.h"
#include "InputTriggers.h"
#include "Tests/WarriorTestInputListener.h"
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

#endif // WITH_DEV_AUTOMATION_TESTS
