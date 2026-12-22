// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsHandReplicationData.generated.h"

/**
 * Per-hand replication data for late-joining users.
 * */

/** Replication data entry for a hand's translucency state. */
USTRUCT()
struct FDrsHandTranslucencyEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FName Reason;

	UPROPERTY()
	bool bTranslucent = false;
};


/** Replication data entry for a hand's colour state. */
USTRUCT()
struct FDrsHandColourEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FName Reason;

	UPROPERTY()
	FLinearColor Colour = FLinearColor::White;
};


/**
 * Replicated data for one hand. The translucency and colour entries are in the order they were first requested, which
 * decides the result to be applied.
 */
USTRUCT()
struct FDrsHandReplicationData
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FName> HiddenState;

	UPROPERTY()
	TArray<FDrsHandTranslucencyEntry> TranslucencyState;

	UPROPERTY()
	TArray<FDrsHandColourEntry> ColourState;

	bool IsEmpty() const { return HiddenState.IsEmpty() && TranslucencyState.IsEmpty() && ColourState.IsEmpty(); }
	void Reset() { HiddenState.Reset(); TranslucencyState.Reset(); ColourState.Reset(); }
};
