// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrPassthrough/DrsXrPassthroughSubsystem.h"

#include "DrsBase/DrsLog.h"
#include "DrsGraphicsUtils/ViewFade/DrsViewFadeLibrary.h"
#include "DrsXrPassthroughBackend.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrPassthroughSubsystem)

using Drs::XrPassthrough::FXrPassthroughBackend;

namespace
{
	namespace PassthroughRequestId
	{
		// SetPassthroughBlend's request. It also marks that a blend's holdout opacity is set, and needs resetting if the
		// request is dropped.
		const FName Blend(TEXT("DRS:PassthroughBlend"));
	}

	namespace PassthroughSuspendReason
	{
		const FName ViewFade(TEXT("DRS:ViewFade"));
	}
}

UDrsXrPassthroughSubsystem* UDrsXrPassthroughSubsystem::Get(const UObject* worldContext, EGetWorldErrorMode errorMode)
{
	const UWorld* world = GEngine ? GEngine->GetWorldFromContextObject(worldContext, errorMode) : nullptr;
	return world ? UGameInstance::GetSubsystem<UDrsXrPassthroughSubsystem>(world->GetGameInstance()) : nullptr;
}

void UDrsXrPassthroughSubsystem::Initialize(FSubsystemCollectionBase& collection)
{
	Super::Initialize(collection);

	FWorldDelegates::OnWorldCleanup.AddUObject(this, &UDrsXrPassthroughSubsystem::OnWorldCleanup);
#if DRS_PASSTHROUGH_SUPPORTED
	UDrsViewFadeLibrary::OnViewFadeOpaqueChanged.AddUObject(this, &UDrsXrPassthroughSubsystem::OnViewFadeOpaqueChanged);
	OnViewFadeOpaqueChanged(UDrsViewFadeLibrary::IsViewFadeOpaque());
#endif
}

void UDrsXrPassthroughSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldCleanup.RemoveAll(this);
#if DRS_PASSTHROUGH_SUPPORTED
	UDrsViewFadeLibrary::OnViewFadeOpaqueChanged.RemoveAll(this);
#endif

	if (Requests.Contains(PassthroughRequestId::Blend))
	{
		UDrsViewFadeLibrary::SetViewHoldoutOpacity(0.0f);
	}

	Requests.Reset();
	UpdatePassthroughState();

	Super::Deinitialize();
}

bool UDrsXrPassthroughSubsystem::IsPassthroughSupported() const
{
	const FXrPassthroughBackend* backend = Drs::XrPassthrough::GetPassthroughBackend();
	return backend && backend->IsSupported();
}

bool UDrsXrPassthroughSubsystem::RequestPassthrough(const UObject* worldContext, FName requestId)
{
	if (requestId.IsNone())
	{
		DRS_LOG(LogDrsXrPassthrough, Warning, "Passthrough request failed: Invalid ID.");
		return false;
	}

	// A null world context makes the request persistent; one that resolves to no world is a mistake, so it is ignored.
	const UWorld* world = GEngine ? GEngine->GetWorldFromContextObject(worldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (worldContext != nullptr && world == nullptr)
	{
		DRS_LOG(LogDrsXrPassthrough, Warning, "Passthrough request failed: Invalid world context '%s' for request ID '%s'.", *GetNameSafe(worldContext), *requestId.ToString());
		return false;
	}

	DRS_CLOG(!Requests.Contains(requestId), LogDrsXrPassthrough, Log, "Passthrough requested: '%s'.", *requestId.ToString());
	Requests.Add(requestId, world);
	UpdatePassthroughState();
	return true;
}

void UDrsXrPassthroughSubsystem::ReleasePassthrough(FName requestId)
{
	if (Requests.Remove(requestId) > 0)
	{
		DRS_LOG(LogDrsXrPassthrough, Log, "Passthrough released: '%s'.", *requestId.ToString());
		UpdatePassthroughState();
	}
}

void UDrsXrPassthroughSubsystem::SuspendPassthrough(FName reason)
{
	if (reason.IsNone())
	{
		DRS_LOG(LogDrsXrPassthrough, Warning, "Passthrough suspension failed: Invalid reason.");
		return;
	}

	if (!Suspensions.WasVoteCast(reason))
	{
		DRS_LOG(LogDrsXrPassthrough, Log, "Passthrough suspended: '%s'.", *reason.ToString());
		Suspensions.CastVote(reason);
		UpdatePassthroughState();
	}
}

void UDrsXrPassthroughSubsystem::UnsuspendPassthrough(FName reason)
{
	if (Suspensions.WasVoteCast(reason))
	{
		DRS_LOG(LogDrsXrPassthrough, Log, "Passthrough unsuspended: '%s'.", *reason.ToString());
		Suspensions.WithdrawVote(reason);
		UpdatePassthroughState();
	}
}

void UDrsXrPassthroughSubsystem::SetPassthroughBlend(const UObject* worldContext, float amount)
{
	amount = FMath::Clamp(amount, 0.0f, 1.0f);
	
	if (amount <= 0.0f)
	{
		ReleasePassthrough(PassthroughRequestId::Blend);
		UDrsViewFadeLibrary::SetViewHoldoutOpacity(amount);
	}
	else if (RequestPassthrough(worldContext, PassthroughRequestId::Blend))
	{
		UDrsViewFadeLibrary::SetViewHoldoutOpacity(amount);
	}
}

float UDrsXrPassthroughSubsystem::GetPassthroughBlend() const
{
	return UDrsViewFadeLibrary::GetViewHoldoutOpacity();
}

void UDrsXrPassthroughSubsystem::UpdatePassthroughState()
{
	if (FXrPassthroughBackend* backend = Drs::XrPassthrough::GetPassthroughBackend())
	{
		backend->SetPassthroughVisible(IsPassthroughRequested() && !IsPassthroughSuspended());
	}
}

void UDrsXrPassthroughSubsystem::OnWorldCleanup(UWorld* world, bool hasSessionEnded, bool shouldCleanupResources)
{
	TArray<FName> releasedRequests;
	for (const TPair<FName, TWeakObjectPtr<const UWorld>>& request : Requests)
	{
		if (request.Value.Get() == world)
		{
			releasedRequests.Add(request.Key);
		}
	}

	for (const FName& requestId : releasedRequests)
	{
		if (requestId == PassthroughRequestId::Blend)
		{
			UDrsViewFadeLibrary::SetViewHoldoutOpacity(0.0f);
		}

		ReleasePassthrough(requestId);
	}
}

void UDrsXrPassthroughSubsystem::OnViewFadeOpaqueChanged(bool isOpaque)
{
	// Switch while the fade is opaque, where the switch is invisible. Level transitions fade to opaque before the loading
	// screen; after that the scene is no longer submitted, so a see-through background would show passthrough behind the
	// loading screen. Switching early also covers runtimes that take a few frames to apply a blend mode (seen on Meta).
	if (isOpaque)
	{
		SuspendPassthrough(PassthroughSuspendReason::ViewFade);
	}
	else
	{
		UnsuspendPassthrough(PassthroughSuspendReason::ViewFade);
	}
}
