// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsInput/DrsInputContextSubsystem.h"

#include "DrsBase/DrsLog.h"
#include "DrsInput/DrsInputUtils.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsInputContextSubsystem)

DEFINE_LOG_CATEGORY_STATIC(LogDrsInputContext, Log, All);

namespace
{
	// Gets the object that remembers why contexts were added for the local player that the subsystem belongs to.
	UDrsInputContextSubsystem* GetContextSubsystem(const UEnhancedInputLocalPlayerSubsystem* enhancedInput)
	{
		const ULocalPlayer* localPlayer = enhancedInput ? enhancedInput->GetLocalPlayer() : nullptr;
		return localPlayer ? localPlayer->GetSubsystem<UDrsInputContextSubsystem>() : nullptr;
	}
}

void UDrsInputContextSubsystem::AddContext(UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context, int32 priority, FName reason)
{
	// When an input context is added or removed, it can cause some active inputs to be left stuck in an active state.
	// (Input actions will not receive 'Completed' or 'Canceled' events. Any logic that relies on those events will be
	// broken as a result.) We therefore force complete/cancelled events on any dangling or overridden inputs.
	
	if (!ensure(IsValid(context)))
	{
		DRS_LOG(LogDrsInputContext, Error, "Could not add input context 'none' - Invalid context.");
		return;
	}
	
	if (!IsValid(enhancedInput))
	{
		DRS_LOG(LogDrsInputContext, Error, "Could not add input context '%s' - Invalid EnhancedInputLocalPlayerSubsystem.", *context->GetName());
		return;
	}

	UDrsInputContextSubsystem* reasons = GetContextSubsystem(enhancedInput);
	if (!ensure(reasons))
	{
		DRS_LOG(LogDrsInputContext, Error, "Could not add input context '%s' - The local player has no UDrsInputContextSubsystem.", *context->GetName());
		return;
	}
	
	int32 existingPriority = 0;
	if (!enhancedInput->HasMappingContext(context, existingPriority))
	{
		DRS_LOG(LogDrsInputContext, Log, "Adding input context '%s' at priority '%d'", *context->GetName(), priority);
		enhancedInput->AddMappingContext(context, priority);
		Drs::Input::ReleaseOverriddenInputs(enhancedInput, context, priority);
	}
	else if (priority > existingPriority)
	{
		DRS_LOG(LogDrsInputContext, Log, "Increasing priority of input context '%s' from '%d' to '%d'", *context->GetName(), existingPriority, priority);
		enhancedInput->RemoveMappingContext(context);
		enhancedInput->AddMappingContext(context, priority);
		Drs::Input::ReleaseDanglingInputs(enhancedInput, context);
		Drs::Input::ReleaseOverriddenInputs(enhancedInput, context, priority);
	}
	else if (priority < existingPriority)
	{
		DRS_LOG(LogDrsInputContext, Log, "Decreasing priority of input context '%s' from '%d' to '%d'", *context->GetName(), existingPriority, priority);
		enhancedInput->RemoveMappingContext(context);
		enhancedInput->AddMappingContext(context, priority);
		Drs::Input::ReleaseDanglingInputs(enhancedInput, context);
	}
	else
	{
		DRS_CLOG(reasons->HasReason(context, reason), LogDrsInputContext, Log, "Input context '%s' already added with reason '%s'.", *context->GetName(), *reason.ToString());
	}

	// Cache the reasons why we want this context added.
	reasons->AddReason(context, reason);
}

void UDrsInputContextSubsystem::RemoveContext(UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context, FName reason)
{
	// When an input context is added or removed, it can cause some active inputs to be left stuck in an active state.
	// (Input actions will not receive 'Completed' or 'Canceled' events. Any logic that relies on those events will be
	// broken as a result.) We therefore force complete/cancelled events on any dangling or overridden inputs.
	
	if (!ensure(IsValid(context)))
	{
		DRS_LOG(LogDrsInputContext, Error, "Could not remove input context 'none' - Invalid context.");
		return;
	}

	if (!IsValid(enhancedInput))
	{
		// This can happen legitimately during shutdown.
		DRS_LOG(LogDrsInputContext, Verbose, "Could not remove input context '%s' - Invalid EnhancedInputLocalPlayerSubsystem.", *context->GetName());

		return;
	}

	UDrsInputContextSubsystem* reasons = GetContextSubsystem(enhancedInput);
	if (!ensure(reasons))
	{
		DRS_LOG(LogDrsInputContext, Error, "Could not remove input context '%s' - The local player has no UDrsInputContextSubsystem.", *context->GetName());
		return;
	}
	
	if (!reasons->RemoveReason(context, reason))
	{
		DRS_LOG(LogDrsInputContext, Log, "Skipping removal of input context '%s' for reasons: %s.", *context->GetName(), *reasons->GetReasonsString(context));
	}
	else if (enhancedInput->HasMappingContext(context))
	{
		DRS_LOG(LogDrsInputContext, Log, "Removing input context '%s'", *context->GetName());
		enhancedInput->RemoveMappingContext(context);
		Drs::Input::ReleaseDanglingInputs(enhancedInput, context);
	}
	else
	{
		DRS_LOG(LogDrsInputContext, Log, "Input context '%s' already removed.", *context->GetName());
	}
}

void UDrsInputContextSubsystem::AddReason(const UInputMappingContext* context, FName reason)
{
	if (context)
	{
		ActiveInputContexts.FindOrAdd(context).Add(reason);
	}
}

bool UDrsInputContextSubsystem::RemoveReason(const UInputMappingContext* context, FName reason)
{
	if (TSet<FName>* reasons = context ? ActiveInputContexts.Find(context) : nullptr)
	{
		reasons->Remove(reason);
		if (reasons->IsEmpty())
		{
			ActiveInputContexts.Remove(context);
			return true;
		}

		return false;
	}

	return true;
}

bool UDrsInputContextSubsystem::HasReason(const UInputMappingContext* context, FName reason) const
{
	const TSet<FName>* reasons = context ? ActiveInputContexts.Find(context) : nullptr;
	return reasons && reasons->Contains(reason);
}

TArray<FName> UDrsInputContextSubsystem::GetReasons(const UInputMappingContext* context) const
{
	const TSet<FName>* reasons = context ? ActiveInputContexts.Find(context) : nullptr;
	return reasons ? reasons->Array() : TArray<FName>();
}

FString UDrsInputContextSubsystem::GetReasonsString(const UInputMappingContext* context) const
{
	FString reasonsString;

	for (const FName& reason : GetReasons(context))
	{
		if (!reasonsString.IsEmpty())
		{
			reasonsString += ", ";
		}

		reasonsString += reason.ToString();
	}

	return reasonsString;
}

void UDrsInputContextSubsystem::PrintReasons(const UInputMappingContext* context) const
{
	if (context)
	{
		if (ActiveInputContexts.Contains(context))
		{
			DRS_LOG(LogDrsInputContext, Log, "Input context '%s' was added with the following specified reasons: %s.", *context->GetName(), *GetReasonsString(context));
		}
		else
		{
			DRS_LOG(LogDrsInputContext, Log, "Input context '%s' was not added with any specified reasons.", *context->GetName());
		}
	}
}
