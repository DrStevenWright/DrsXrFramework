// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsInput/MotionController/DrsMotionControllerInputComponent.h"

#include "DrsBase/DrsLog.h"
#include "DrsBase/Utils/DrsEnumToString.h"
#include "DrsInput/DrsEnhancedInputComponent.h"
#include "DrsInput/DrsInputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsMotionControllerInputComponent)

DEFINE_LOG_CATEGORY_STATIC(LogDrsMotionControllerInput, Log, All);

using Drs::Input::FMotionControllerHandKeys;
using Drs::Input::FMotionInputKey;

namespace
{
	// A thumb sensor that still reports a touch once the thumbstick has rested this long, when the thumb must have moved
	// to the buttons, is suspected stuck. It is treated as broken if it still does so after the confirmation time.
	namespace ThumbSensorFault
	{
		constexpr float IdleTime = 1.0f;
		constexpr float ConfirmTime = 0.2f;
	}
}

UDrsMotionControllerInputComponent::UDrsMotionControllerInputComponent()
{
	// Ticks only while a stuck thumb sensor is suspected.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UDrsMotionControllerInputComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	ReleaseAllForwardedKeys();
	Super::EndPlay(endPlayReason);
}

void UDrsMotionControllerInputComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	if (ThumbSensorCheckTime >= 0.0 && GetTime() >= ThumbSensorCheckTime)
	{
		ConfirmThumbSensorFault();
	}
}

//----------------------------------------------------------------------------------------------------------------------
// Input binding
//----------------------------------------------------------------------------------------------------------------------

void UDrsMotionControllerInputComponent::SetHand(EDrsHand hand)
{
	if (bInputBindingsAdded)
	{
		DRS_LOG(LogDrsMotionControllerInput, Error, "The hand can't be changed once input bindings have been added.");
		return;
	}

	Hand = hand;
}

void UDrsMotionControllerInputComponent::AddInputBindings(UDrsEnhancedInputComponent* inputComponent, const UDrsInputMappingContext* context)
{
	// Binds to the motion controller actions (found by action ID) in the given context.
	// Any forwarded input that is no longer wanted is released in response to RemoveInputBindings or EndPlay.
	if (bInputBindingsAdded || !context || !ensure(inputComponent))
	{
		return;
	}
	
	const FMotionControllerHandKeys& keys = Drs::Input::GetMotionControllerKeysForHand(Hand);
	
	BindButton(inputComponent, context, keys.Menu);
	BindButton(inputComponent, context, keys.Grip);
	BindButton(inputComponent, context, keys.Trigger);
	BindButton(inputComponent, context, keys.TriggerTouch);
	BindButton(inputComponent, context, keys.Button1);
	BindButton(inputComponent, context, keys.Button1Touch);
	BindButton(inputComponent, context, keys.Button2);
	BindButton(inputComponent, context, keys.Button2Touch);
	BindButton(inputComponent, context, keys.Thumb);
	BindButton(inputComponent, context, keys.ThumbTouch);

	BindAxis(inputComponent, context, keys.GripAxis);
	BindAxis(inputComponent, context, keys.TriggerAxis);
	BindAxis(inputComponent, context, keys.ThumbstickX);
	BindAxis(inputComponent, context, keys.ThumbstickY);

	bInputBindingsAdded = true;
}

void UDrsMotionControllerInputComponent::RemoveInputBindings(UDrsEnhancedInputComponent* inputComponent)
{
	if (bInputBindingsAdded && inputComponent)
	{
		inputComponent->ClearBindingsForObject(this);
	}

	bInputBindingsAdded = false;
	ReleaseAllForwardedKeys();
}

void UDrsMotionControllerInputComponent::BindButton(UDrsEnhancedInputComponent* inputComponent, const UDrsInputMappingContext* context, const FMotionInputKey& key)
{
	// NOTE: If multiple input triggers are used on an action, we get a "cancelled" event rather than a "completed" one,
	// so both are treated as releases. Otherwise, an input could get stuck in a pressed state.
	
	const FMotionInputKey* keyPtr = &key; // Keys have static storage duration, so the pointer stays valid.
	inputComponent->BindActionID(context, key.ActionID, ETriggerEvent::Started, this, &UDrsMotionControllerInputComponent::OnButtonStarted, keyPtr);
	inputComponent->BindActionID(context, key.ActionID, ETriggerEvent::Completed, this, &UDrsMotionControllerInputComponent::OnInputEnded, keyPtr);
	inputComponent->BindActionID(context, key.ActionID, ETriggerEvent::Canceled, this, &UDrsMotionControllerInputComponent::OnInputEnded, keyPtr);
}

void UDrsMotionControllerInputComponent::BindAxis(UDrsEnhancedInputComponent* inputComponent, const UDrsInputMappingContext* context, const FMotionInputKey& key)
{
	// NOTE: If multiple input triggers are used on an action, we get a "cancelled" event rather than a "completed" one,
	// so both are treated as releases. Otherwise, an input could get stuck in a pressed state.
	
	const FMotionInputKey* keyPtr = &key;
	inputComponent->BindActionID(context, key.ActionID, ETriggerEvent::Triggered, this, &UDrsMotionControllerInputComponent::OnAxisTriggered, keyPtr);
	inputComponent->BindActionID(context, key.ActionID, ETriggerEvent::Completed, this, &UDrsMotionControllerInputComponent::OnInputEnded, keyPtr);
	inputComponent->BindActionID(context, key.ActionID, ETriggerEvent::Canceled, this, &UDrsMotionControllerInputComponent::OnInputEnded, keyPtr);
}

void UDrsMotionControllerInputComponent::OnButtonStarted(const FMotionInputKey* key)
{
	HandleInput(*key, true, 1.0f);
}

void UDrsMotionControllerInputComponent::OnInputEnded(const FMotionInputKey* key)
{
	HandleInput(*key, false, 0.0f);
}

void UDrsMotionControllerInputComponent::OnAxisTriggered(const FInputActionValue& value, const FMotionInputKey* key)
{
	HandleInput(*key, true, value.Get<float>());
}

void UDrsMotionControllerInputComponent::HandleInput(const FMotionInputKey& key, bool isActive, float value)
{
	// Handle one event from the motion controller actions: a press or axis update (isActive true, with its value),
	// or an end. The input bindings call this, and tests can too.
	const FMotionControllerHandKeys& keys = Drs::Input::GetMotionControllerKeysForHand(Hand);
	const FKey& inputKey = key.InputKey;

	//------------------------------------
	// Sensors
	//------------------------------------
	// The touch sensors are forwarded through the touch state, never directly.
	if (inputKey == keys.TriggerTouch.InputKey)
	{
		HandleTriggerTouch(isActive);
		return;
	}

	if (inputKey == keys.ThumbTouch.InputKey)
	{
		HandleThumbTouch(isActive);
		return;
	}

	if (inputKey == keys.Button1Touch.InputKey)
	{
		HandleButtonTouch(0, isActive);
		return;
	}
	
	if (inputKey == keys.Button2Touch.InputKey)
	{
		HandleButtonTouch(1, isActive);
		return;
	}
	
	//------------------------------------
	// Trigger axis
	//------------------------------------
	if (inputKey == keys.TriggerAxis.InputKey)
	{
		if (isActive && value > 0.0f)
		{
			// The trigger sensor's touch event should always come before any depression of the button itself. If it was
			// not received, then we lose trust in trigger sensor and instead manually set the touched state. Trust can be
			// restored when real sensor events are received at the expected moments. (Don't call SetTriggerTouched
			// when the trigger is already touched, since that would cancel a lift that is waiting for the release.)
			if (!bIsTriggerTouched)
			{
				// Once per session: unreliable sensors keep regaining trust and missing again.
				DRS_CLOG_ONCE(bHasTriggerSensor, LogDrsMotionControllerInput, Warning, "The %s trigger button was depressed without its sensor reporting a touch. Trigger touches will therefore be simulated until the fault is resolved (logged once per session).", *Drs::EnumToString(Hand));
				bHasTriggerSensor = false;
				SetTriggerTouched(true);
			}

			TriggerAxisValue = value;
			ForwardKeyPressed(key, value);
		}
		else if (!isActive)
		{
			// The trigger sensor's lift event should always come after any release of the button itself. In the absence
			// of a trusted trigger sensor, or if the lift event was received too early, then we manually clear the touched
			// state now.
			TriggerAxisValue = 0.0f;
			ForwardKeyReleased(key);
			
			if (bIsTriggerLiftPending || (!bHasTriggerSensor && !bIsTriggerDown))
			{
				SetTriggerTouched(false);
			}
		}

		return;
	}

	//------------------------------------
	// Trigger button
	//------------------------------------
	if (inputKey == keys.Trigger.InputKey)
	{
		bIsTriggerDown = isActive;
		
		if (isActive)
		{
			ForwardKeyPressed(key, value);
		}
		else
		{
			ForwardKeyReleased(key);
			
			if (!bHasTriggerSensor && TriggerAxisValue == 0.0f)
			{
				SetTriggerTouched(false);
			}
		}

		return;
	}

	//------------------------------------
	// Thumbstick
	//------------------------------------
	if (inputKey == keys.ThumbstickX.InputKey || inputKey == keys.ThumbstickY.InputKey)
	{
		double& axis = (inputKey == keys.ThumbstickX.InputKey) ? ThumbstickValue.X : ThumbstickValue.Y;
		axis = isActive ? value : 0.0f;
		if (axis != 0.0)
		{
			// Without a working sensor, moving the thumbstick counts as touching it.
			ThumbstickActiveTime = GetTime();
			SimulateThumbTouch(true);
			ForwardKeyPressed(key, value);
		}
		else
		{
			ForwardKeyReleased(key);
		}

		return;
	}

	//------------------------------------
	// Thumbstick button
	//------------------------------------
	if (inputKey == keys.Thumb.InputKey)
	{
		// Without a working sensor, pressing the thumbstick counts as touching it.
		if (isActive)
		{
			SimulateThumbTouch(true);
		}
	}
	
	//------------------------------------
	// Menu button
	//------------------------------------
	else if (inputKey == keys.Menu.InputKey)
	{
		bIsMenuPressed = isActive;

		// Whatever the thumbstick sensor reports, a menu button press indicates the thumb is no longer on the thumbstick.
		if (isActive)
		{
			OnThumbLeftThumbstick();
		}
	}
	
	//------------------------------------
	// Face buttons
	//------------------------------------
	else if (inputKey == keys.Button1.InputKey || inputKey == keys.Button2.InputKey)
	{
		// Whatever the thumbstick sensor reports, a face button press indicates the thumb is no longer on the thumbstick.
		if (isActive)
		{
			OnThumbLeftThumbstick();
		}
		
		// Whatever the button sensors report, a face button press counts as touching it.
		const int32 buttonIndex = (inputKey == keys.Button1.InputKey) ? 0 : 1;
		const bool isSimulatedTouch = !bHasButtonSensor && !bIsTrackedHand;

		if (isActive)
		{
			if (isSimulatedTouch)
			{
				SetButtonTouched(buttonIndex, true);
			}

			ForwardKeyPressed(key, value);
		}
		else
		{
			ForwardKeyReleased(key);

			if (isSimulatedTouch)
			{
				SetButtonTouched(buttonIndex, false);
			}
		}

		return;
	}

	//------------------------------------
	// Grip axis
	//------------------------------------
	if (inputKey == keys.GripAxis.InputKey)
	{
		GripAxisValue = isActive ? value : 0.0f;
	}
	
	//------------------------------------
	// Default
	//------------------------------------
	// Forward all inputs that have not already been custom-handled and early-outed.
	if (isActive)
	{
		ForwardKeyPressed(key, value);
	}
	else
	{
		ForwardKeyReleased(key);
	}
}

void UDrsMotionControllerInputComponent::ForwardKeyPressed(const FMotionInputKey& key, float value)
{
	if (APlayerController* playerController = GetPlayerController())
	{
		playerController->InputKey(FInputKeyEventArgs::CreateSimulated(key.InputKey, IE_Pressed, value));
		ForwardedKeys.Add(key.InputKey);
	}
}

void UDrsMotionControllerInputComponent::ForwardKeyReleased(const FMotionInputKey& key)
{
	if (ForwardedKeys.Remove(key.InputKey) > 0)
	{
		if (APlayerController* playerController = GetPlayerController())
		{
			playerController->InputKey(FInputKeyEventArgs::CreateSimulated(key.InputKey, IE_Released, 0.0f));
		}
	}
}

void UDrsMotionControllerInputComponent::ReleaseAllForwardedKeys()
{
	DRS_CLOG(!ForwardedKeys.IsEmpty(), LogDrsMotionControllerInput, Verbose, "Releasing %d forwarded input keys for %s hand.", ForwardedKeys.Num(), *Drs::EnumToString(Hand));
	
	// The touch state follows the forwarded keys.
	bIsTriggerTouched = false;
	bIsThumbTouched = false;
	bIsButtonTouched[0] = false;
	bIsButtonTouched[1] = false;
	bIsTriggerLiftPending = false;
	TriggerAxisValue = 0.0f;
	GripAxisValue = 0.0f;
	bIsMenuPressed = false;

	if (ForwardedKeys.IsEmpty())
	{
		return;
	}

	if (APlayerController* playerController = GetPlayerController())
	{
		for (const FKey& key : ForwardedKeys)
		{
			playerController->InputKey(FInputKeyEventArgs::CreateSimulated(key, IE_Released, 0.0f));
		}
	}

	ForwardedKeys.Reset();
}

void UDrsMotionControllerInputComponent::RebuildMappingsForAssumedTouch()
{
	// Apply any pending mapping changes, before a touch is assumed.
	// (Enhanced Input ignores a key that is already down when a mapping is created, until it is released, which would
	// swallow the first real lift.)
	const APlayerController* playerController = GetPlayerController();
	if (UEnhancedInputLocalPlayerSubsystem* subsystem = playerController ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(playerController->GetLocalPlayer()) : nullptr)
	{
		FModifyContextOptions options;
		options.bForceImmediately = true;
		subsystem->RequestRebuildControlMappings(options);
	}
}

//----------------------------------------------------------------------------------------------------------------------
// Accessors
//----------------------------------------------------------------------------------------------------------------------

void UDrsMotionControllerInputComponent::SetTrackedHand(bool isTrackedHand)
{
	if (isTrackedHand == bIsTrackedHand)
	{
		return;
	}

	bIsTrackedHand = isTrackedHand;
	if (isTrackedHand)
	{
		bIsTriggerLiftPending = false;
		SetTriggerTouched(false);
		SetThumbTouched(false);
		SetButtonTouched(0, false);
		SetButtonTouched(1, false);
	}
	else
	{
		// For controllers, by default, the fingers are taken to rest on the trigger and thumbstick.
		RebuildMappingsForAssumedTouch();
		SetTriggerTouched(true);
		SetThumbTouched(true);
	}
}

APlayerController* UDrsMotionControllerInputComponent::GetPlayerController() const
{
	const APawn* pawn = Cast<APawn>(GetOwner());
	return pawn ? Cast<APlayerController>(pawn->GetController()) : nullptr;
}

double UDrsMotionControllerInputComponent::GetTime() const
{
	const UWorld* world = GetWorld();
	return world ? world->GetRealTimeSeconds() : FPlatformTime::Seconds();
}

//----------------------------------------------------------------------------------------------------------------------
// Sensors
//----------------------------------------------------------------------------------------------------------------------

void UDrsMotionControllerInputComponent::SetTriggerSensorMode(EDrsMotionControllerSensorMode mode)
{
	// Reset existing trigger sensor state and by default assume the finger to be resting on it. Because that touch is
	// assumed, the check for a missed touch in HandleInput can't catch a 'Supported' sensor that never reports.
	TriggerSensorMode = mode;
	bHasTriggerSensor = (mode == EDrsMotionControllerSensorMode::Supported);
	bIsTriggerLiftPending = false;

	if (!bIsTrackedHand)
	{
		RebuildMappingsForAssumedTouch();
		SetTriggerTouched(true);
	}
}

void UDrsMotionControllerInputComponent::SetThumbSensorMode(EDrsMotionControllerSensorMode mode)
{
	// Reset existing thumb sensor state and by default assume the finger to be resting on it.
	ThumbSensorMode = mode;
	bHasThumbSensor = (mode == EDrsMotionControllerSensorMode::Supported);
	ThumbSensorCheckTime = -1.0;
	SetComponentTickEnabled(false);

	if (!bIsTrackedHand)
	{
		RebuildMappingsForAssumedTouch();
		SetThumbTouched(true);
	}
}

void UDrsMotionControllerInputComponent::SetButtonSensorMode(EDrsMotionControllerSensorMode mode)
{
	// Reset existing button sensor state and by default assume the finger to be resting on it.
	ButtonSensorMode = mode;
	bHasButtonSensor = (mode == EDrsMotionControllerSensorMode::Supported);
	SetButtonTouched(0, false);
	SetButtonTouched(1, false);
}

void UDrsMotionControllerInputComponent::HandleTriggerTouch(bool isTouched)
{
	if (TriggerSensorMode == EDrsMotionControllerSensorMode::Unsupported || bIsTrackedHand)
	{
		return;
	}

	bHasTriggerSensor = true;

	if (isTouched)
	{
		SetTriggerTouched(true);
	}
	else if (bIsTriggerTouched && TriggerAxisValue > 0.0f)
	{
		DRS_LOG(LogDrsMotionControllerInput, Verbose, "The trigger sensor lifted while the trigger was still pressed (%.2f), so the lift waits for the release.", TriggerAxisValue);
		bIsTriggerLiftPending = true;
	}
	else
	{
		SetTriggerTouched(false);
	}
}

void UDrsMotionControllerInputComponent::HandleThumbTouch(bool isTouched)
{
	if (ThumbSensorMode == EDrsMotionControllerSensorMode::Unsupported || bIsTrackedHand)
	{
		return;
	}

	bHasThumbSensor = true;
	ThumbSensorCheckTime = -1.0;
	SetComponentTickEnabled(false);
	SetThumbTouched(isTouched);
}

void UDrsMotionControllerInputComponent::HandleButtonTouch(int32 buttonIndex, bool isTouched)
{
	if (ButtonSensorMode == EDrsMotionControllerSensorMode::Unsupported || bIsTrackedHand)
	{
		return;
	}

	bHasButtonSensor = true;
	if (isTouched)
	{
		OnThumbLeftThumbstick();
	}
	SetButtonTouched(buttonIndex, isTouched);
}

void UDrsMotionControllerInputComponent::SetTriggerTouched(bool isTouched)
{
	bIsTriggerLiftPending = false;
	if (isTouched == bIsTriggerTouched)
	{
		return;
	}

	bIsTriggerTouched = isTouched;
	const FMotionInputKey& key = Drs::Input::GetMotionControllerKeysForHand(Hand).TriggerTouch;
	isTouched ? ForwardKeyPressed(key, 1.0f) : ForwardKeyReleased(key);
}

void UDrsMotionControllerInputComponent::SetThumbTouched(bool isTouched)
{
	if (isTouched == bIsThumbTouched)
	{
		return;
	}

	bIsThumbTouched = isTouched;
	const FMotionInputKey& key = Drs::Input::GetMotionControllerKeysForHand(Hand).ThumbTouch;
	isTouched ? ForwardKeyPressed(key, 1.0f) : ForwardKeyReleased(key);
}

void UDrsMotionControllerInputComponent::SetButtonTouched(int32 buttonIndex, bool isTouched)
{
	if (isTouched == bIsButtonTouched[buttonIndex])
	{
		return;
	}

	bIsButtonTouched[buttonIndex] = isTouched;
	const FMotionControllerHandKeys& keys = Drs::Input::GetMotionControllerKeysForHand(Hand);
	const FMotionInputKey& key = (buttonIndex == 0) ? keys.Button1Touch : keys.Button2Touch;
	isTouched ? ForwardKeyPressed(key, 1.0f) : ForwardKeyReleased(key);
}

void UDrsMotionControllerInputComponent::OnThumbLeftThumbstick()
{
	// Called when we know the thumb must have left the thumbstick (because it is interacting with something else).
	CheckThumbSensor();
	SimulateThumbTouch(false);
}

void UDrsMotionControllerInputComponent::SimulateThumbTouch(bool isTouched)
{
	// Without a working thumb sensor, simulates a thumb touch event based on what we know of the thumb's movements.
	if (!bHasThumbSensor && !bIsTrackedHand)
	{
		SetThumbTouched(isTouched);
	}
}

//----------------------------------------------------------------------------------------------------------------------
// Fault handling
//----------------------------------------------------------------------------------------------------------------------

void UDrsMotionControllerInputComponent::CheckThumbSensor()
{
	// Called when the thumb must have left the thumbstick. A sensor that still reports a touch may be stuck.
	if (bHasThumbSensor && bIsThumbTouched && ThumbSensorCheckTime < 0.0 && GetThumbstickIdleTime() > ThumbSensorFault::IdleTime)
	{
		ThumbSensorCheckTime = GetTime() + ThumbSensorFault::ConfirmTime;
		SetComponentTickEnabled(true);
	}
}

void UDrsMotionControllerInputComponent::ConfirmThumbSensorFault()
{
	ThumbSensorCheckTime = -1.0;
	SetComponentTickEnabled(false);

	if (bHasThumbSensor && bIsThumbTouched && GetThumbstickIdleTime() > ThumbSensorFault::IdleTime)
	{
		// Once per session: unreliable sensors keep regaining trust and sticking again.
		DRS_LOG_ONCE(LogDrsMotionControllerInput, Warning, "The %s thumb sensor seems stuck. Thumbstick touches will therefore be simulated until the fault is resolved (logged once per session).", *Drs::EnumToString(Hand));
		bHasThumbSensor = false;
		SetThumbTouched(false);
	}
}

float UDrsMotionControllerInputComponent::GetThumbstickIdleTime() const
{
	return ThumbstickValue.IsZero() ? static_cast<float>(GetTime() - ThumbstickActiveTime) : 0.0f;
}
