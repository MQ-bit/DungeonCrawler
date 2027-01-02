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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInputRollCancelTest, "DungeonCrawler.Input.RollWaitsForTheStrike",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInputRollCancelTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FAbilityTestRig Rig;
	const FGameplayTag RollInput = WarriorGameplayTags::InputTag_Roll;
	FGameplayAbilitySpec RollSpec(UWarriorTestRollAbility::StaticClass());
	RollSpec.GetDynamicSpecSourceTags().AddTag(RollInput);
	const FGameplayAbilitySpecHandle Roll = Rig.ASC->GiveAbility(RollSpec);
	const FGameplayAbilitySpecHandle Attack = Rig.ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestLightAttackAbility::StaticClass()));
	const auto IsActive = [&Rig](FGameplayAbilitySpecHandle Handle) { return Rig.ASC->FindAbilitySpecFromHandle(Handle)->IsActive(); };
	const auto StartAttack = [&]()
	{
		Rig.ASC->CancelAbilityHandle(Roll);
		Rig.ASC->TryActivateAbility(Attack);
	};

	StartAttack();
	Rig.ASC->OnAbilityInputPressed(RollInput);
	TestTrue(TEXT("the swing is not cut before it strikes"), IsActive(Attack) && !IsActive(Roll));
	Rig.ASC->OpenRecoveryCancel();
	TestTrue(TEXT("the buffered roll cuts the recovery"), !IsActive(Attack) && IsActive(Roll));

	StartAttack();
	Rig.ASC->OnAbilityInputPressed(RollInput);
	TestTrue(TEXT("the next swing waits again"), IsActive(Attack) && !IsActive(Roll));
	Rig.ASC->OnAbilityInputReleased(RollInput);
	Rig.World->TimeSeconds += 1.0;
	Rig.ASC->OpenRecoveryCancel();
	TestTrue(TEXT("a short tap in a long wind-up is remembered"), !IsActive(Attack) && IsActive(Roll));

	StartAttack();
	Rig.ASC->OpenRecoveryCancel();
	TestTrue(TEXT("no press, no roll"), IsActive(Attack) && !IsActive(Roll));
	Rig.ASC->OnAbilityInputPressed(RollInput);
	TestTrue(TEXT("after the strike the roll is immediate"), !IsActive(Attack) && IsActive(Roll));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarriorInputHeldBlockTest, "DungeonCrawler.Input.HeldBlockComesBack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWarriorInputHeldBlockTest::RunTest(const FString& Parameters)
{
	const WarriorTests::FAbilityTestRig Rig;
	const FGameplayTag BlockInput = WarriorGameplayTags::InputTag_MustBeHeld_Block;
	FGameplayAbilitySpec BlockSpec(UWarriorTestBlockAbility::StaticClass());
	BlockSpec.GetDynamicSpecSourceTags().AddTag(BlockInput);
	const FGameplayAbilitySpecHandle Block = Rig.ASC->GiveAbility(BlockSpec);
	const FGameplayAbilitySpecHandle Attack = Rig.ASC->GiveAbility(FGameplayAbilitySpec(UWarriorTestLightAttackAbility::StaticClass()));

	const auto IsActive = [&Rig](FGameplayAbilitySpecHandle Handle) { return Rig.ASC->FindAbilitySpecFromHandle(Handle)->IsActive(); };

	TestFalse(TEXT("nothing held, nothing comes back"), Rig.ASC->TryReactivateHeldAbility());
	Rig.ASC->OnAbilityInputPressed(BlockInput);
	TestFalse(TEXT("already blocking"), Rig.ASC->TryReactivateHeldAbility());
	Rig.ASC->CancelAbilityHandle(Block);
	TestTrue(TEXT("a hit dropped the guard: it comes back"), Rig.ASC->TryReactivateHeldAbility());

	Rig.ASC->CancelAbilityHandle(Block);
	Rig.ASC->TryActivateAbility(Attack);
	TestFalse(TEXT("a swing is not cut"), Rig.ASC->TryReactivateHeldAbility());
	Rig.ASC->OnAbilityInputReleased(BlockInput);
	Rig.ASC->OnAbilityInputPressed(BlockInput);
	TestTrue(TEXT("nor by a fresh press"), IsActive(Attack) && !IsActive(Block));
	Rig.ASC->OpenRecoveryCancel();
	TestTrue(TEXT("the held press raises the guard after the strike"), Rig.ASC->TryReactivateHeldAbility() && !IsActive(Attack));

	Rig.ASC->OnAbilityInputReleased(BlockInput);
	Rig.ASC->TryActivateAbility(Attack);
	Rig.ASC->OpenRecoveryCancel();
	Rig.ASC->OnAbilityInputPressed(BlockInput);
	TestTrue(TEXT("a press after the strike guards at once"), IsActive(Block) && !IsActive(Attack));
	Rig.ASC->CancelAbilityHandle(Block);
	Rig.ASC->AddLooseGameplayTag(WarriorGameplayTags::Shared_Status_Dead);
	TestFalse(TEXT("the dead do not raise it"), Rig.ASC->TryReactivateHeldAbility());
	Rig.ASC->RemoveLooseGameplayTag(WarriorGameplayTags::Shared_Status_Dead);
	Rig.ASC->OnAbilityInputReleased(BlockInput);
	TestFalse(TEXT("released: stays down"), Rig.ASC->TryReactivateHeldAbility());
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
