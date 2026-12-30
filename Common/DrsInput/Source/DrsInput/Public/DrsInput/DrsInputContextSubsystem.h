// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Subsystems/LocalPlayerSubsystem.h"
#include "UObject/ObjectKey.h"

#include "DrsInputContextSubsystem.generated.h"

class UEnhancedInputLocalPlayerSubsystem;
class UInputMappingContext;

/**
 * Remembers, for one local player, why each input mapping context was added. A context is only removed once every reason
 * for it has been withdrawn. The reasons belong to the local player, so they are never shared between players or between
 * play sessions, and they don't depend on any pawn or input component.
 */
UCLASS()
class DRSINPUT_API UDrsInputContextSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:

	/**
	 * Adds a context for a reason, or raises or lowers its priority if it is already added. Releases any inputs that this
	 * leaves dangling or overridden.
	 */
	static void AddContext(UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context, int32 priority, FName reason);

	/** Withdraws a reason for a context, and removes the context once it has no reasons left. */
	static void RemoveContext(UEnhancedInputLocalPlayerSubsystem* enhancedInput, const UInputMappingContext* context, FName reason);

	/** Records a reason for the context to be added, without adding it. Prefer AddContext. */
	void AddReason(const UInputMappingContext* context, FName reason);

	/** Withdraws a reason, without removing the context. Returns true if no reasons are left, or there never were any. */
	bool RemoveReason(const UInputMappingContext* context, FName reason);

	bool HasReason(const UInputMappingContext* context, FName reason) const;

	TArray<FName> GetReasons(const UInputMappingContext* context) const;
	FString GetReasonsString(const UInputMappingContext* context) const;
	void PrintReasons(const UInputMappingContext* context) const;

private:

	// Keyed by the context object, not its name, so that two contexts with the same name in different folders stay apart.
	TMap<TObjectKey<const UInputMappingContext>, TSet<FName>> ActiveInputContexts;
};
