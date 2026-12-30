// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsInput/DrsInputUtils.h"

#include "DrsInput/DrsEnhancedInputComponent.h"
#include "DrsInput/DrsEnhancedPlayerInput.h"
#include "DrsInput/DrsInputContextSubsystem.h"
#include "DrsInput/DrsInputLog.h"
#include "DrsInput/DrsInputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"

UEnhancedInputLocalPlayerSubsystem* Drs::Input::GetEnhancedInputSubsystem(const UObject* worldContext)
{
	if (const APlayerController* controller = UGameplayStatics::GetPlayerController(worldContext, 0))
	{
		return ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(controller->GetLocalPlayer());
	}

	return nullptr;
}

void Drs::Input::AddInputContext(const UObject* worldContext, const FDrsInputContextDefinition& contextDefinition, FName reason)
{
	AddInputContext(worldContext, contextDefinition.Context, contextDefinition.Priority, reason);
}

void Drs::Input::RemoveInputContext(const UObject* worldContext, const FDrsInputContextDefinition& contextDefinition, FName reason)
{
	RemoveInputContext(worldContext, contextDefinition.Context, reason);
}

void Drs::Input::AddInputContext(const UObject* worldContext, const FDrsInputContextDefinitionTwoHands& contextDefinition, EDrsHandMask hands, FName reason)
{
	if (hands == EDrsHandMask::None)
	{
		DRS_LOG(LogDrsInput, Warning, "Cannot add input context definition - no hand specified.");
		ensure(false); // Help to debug which context is failing.
		return;
	}

	if (Drs::Contains(hands, EDrsHand::Left))
	{
		AddInputContext(worldContext, contextDefinition.LeftHandContext, contextDefinition.Priority, reason);
	}

	if (Drs::Contains(hands, EDrsHand::Right))
	{
		AddInputContext(worldContext, contextDefinition.RightHandContext, contextDefinition.Priority, reason);
	}
}

void Drs::Input::RemoveInputContext(const UObject* worldContext, const FDrsInputContextDefinitionTwoHands& contextDefinition, EDrsHandMask hands, FName reason)
{
	if (hands == EDrsHandMask::None)
	{
		DRS_LOG(LogDrsInput, Warning, "Cannot remove input context definition - no hand specified.");
		ensure(false); // Help to debug which context is failing.
		return;
	}

	if (Drs::Contains(hands, EDrsHand::Left))
	{
		RemoveInputContext(worldContext, contextDefinition.LeftHandContext, reason);
	}

	if (Drs::Contains(hands, EDrsHand::Right))
	{
		RemoveInputContext(worldContext, contextDefinition.RightHandContext, reason);
	}
}

void Drs::Input::AddInputContextToSubsystem(UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context, int32 priority, FName reason)
{
	UDrsInputContextSubsystem::AddContext(enhancedInput, context, priority, reason);
}

void Drs::Input::RemoveInputContextFromSubsystem(UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context, FName reason)
{
	UDrsInputContextSubsystem::RemoveContext(enhancedInput, context, reason);
}

bool Drs::Input::HasMappingForAction(const UInputMappingContext* context, const UInputAction* action)
{
	if (context && action)
	{
		for (const FEnhancedActionKeyMapping& mapping : context->GetMappings())
		{
			if (mapping.Action == action)
			{
				return true;
			}
		}
	}

	return false;
}

TOptional<EDrsHand> Drs::Input::GetHandForInputAction(const UInputAction* action)
{
	// For actions that *might* be bound to a specific hand, this method attempts to determine which hand triggered the
	// action. For example, some actions might have an additional "non-VR" variant which would not be bound to a specific
	// hand.
	if (const UDrsInputAction* drsAction = Cast<UDrsInputAction>(action))
	{
		return Drs::ToHand(drsAction->GetHands());
	}

	return TOptional<EDrsHand>();
}

TOptional<EDrsHand> Drs::Input::GetHandForInputAction(const UInputAction* action, const UInputMappingContext* leftHandContext, const UInputMappingContext* rightHandContext)
{
	// For actions that are *expected* to be bound to a specific hand, this method attempts to determine which hand
	// triggered the action. In such cases, actions would typically be mapped in separate left- and right-hand input
	// contexts. So we can use that as a fallback criteria if no hand type is specified on the action itself.
	if (const TOptional<EDrsHand> taggedHand = GetHandForInputAction(action))
	{
		return taggedHand;
	}

	const bool isMappedToLeftHand = HasMappingForAction(leftHandContext, action);
	const bool isMappedToRightHand = HasMappingForAction(rightHandContext, action);

	if (isMappedToLeftHand && !isMappedToRightHand)
	{
		return EDrsHand::Left;
	}

	if (isMappedToRightHand && !isMappedToLeftHand)
	{
		return EDrsHand::Right;
	}

	DRS_LOG(LogDrsInput, Warning, "Could not determine hand type for input action '%s'", action ? *action->GetName() : TEXT("None"));

	return TOptional<EDrsHand>();
}

void Drs::Input::ClearBindingsForContext(UEnhancedInputComponent* inputComponent, const UObject* owner, const UInputMappingContext* context)
{
	if (inputComponent == nullptr || owner == nullptr || context == nullptr)
	{
		return;
	}
	
	const auto& bindings = inputComponent->GetActionEventBindings();
	for (int32 index = bindings.Num() - 1; index >= 0; --index)
	{
		if (bindings[index]->IsBoundToObject(owner) && HasMappingForAction(context, bindings[index]->GetAction()))
		{
			inputComponent->RemoveActionEventBinding(index);
		}
	}
}

void Drs::Input::ClearBindingsForHands(UEnhancedInputComponent* inputComponent, UObject* owner, EDrsHandMask hands)
{
	if (inputComponent == nullptr || owner == nullptr || hands == EDrsHandMask::None)
	{
		return;
	}

	if (hands == EDrsHandMask::Both)
	{
		inputComponent->ClearBindingsForObject(owner);
		return;
	}

	const auto& bindings = inputComponent->GetActionEventBindings();
	for (int32 index = bindings.Num() - 1; index >= 0; --index)
	{
		if (const UDrsInputAction* action = Cast<UDrsInputAction>(bindings[index]->GetAction()))
		{
			if (action->GetHands() == hands && bindings[index]->IsBoundToObject(owner))
			{
				inputComponent->RemoveActionEventBinding(index);
			}
		}
	}
}

void Drs::Input::ReleaseDanglingInputs(const UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context)
{
	if (UDrsEnhancedPlayerInput* playerInput = enhancedInput ? Cast<UDrsEnhancedPlayerInput>(enhancedInput->GetPlayerInput()) : nullptr)
	{
		// Delay required to prevent stray Triggered events after the dangling action(s) have been completed.
		playerInput->GetWorld()->GetTimerManager().SetTimerForNextTick([weakPlayerInput = MakeWeakObjectPtr(playerInput), weakContext = MakeWeakObjectPtr(context)]()
		{
			UDrsEnhancedPlayerInput* playerInput = weakPlayerInput.Get();
			if (IsValid(playerInput))
			{
				playerInput->ReleaseDanglingInputs(weakContext.Get());
			}
		});
	}
}

void Drs::Input::ReleaseOverriddenInputs(const UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context, int32 priority)
{
	// Sometimes UE handles this case natively and sometimes it doesn't. :-/
	if (UDrsEnhancedPlayerInput* playerInput = enhancedInput ? Cast<UDrsEnhancedPlayerInput>(enhancedInput->GetPlayerInput()) : nullptr)
	{
		playerInput->ReleaseOverriddenInputs(context, priority);
	}
}

void Drs::Input::FlushPressedKeys(const UObject* worldContext)
{
	const UEnhancedInputLocalPlayerSubsystem* enhancedInputSubsystem = GetEnhancedInputSubsystem(worldContext);
	if (UEnhancedPlayerInput* playerInput = enhancedInputSubsystem ? enhancedInputSubsystem->GetPlayerInput() : nullptr)
	{
		playerInput->FlushPressedKeys();
	}
}
