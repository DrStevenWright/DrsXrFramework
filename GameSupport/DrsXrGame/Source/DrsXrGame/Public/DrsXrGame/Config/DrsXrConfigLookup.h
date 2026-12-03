// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsXrConfigLookup.generated.h"

class FDataValidationContext;

namespace Drs::XrGame::Config
{
	/** The local device and runtime, matched against config entries. Only the owning client can build it. */
	struct FLookupQuery
	{
		/** The HMD's device name. */
		FString DeviceName;

		/** The OpenXR runtime, as the arbiter names it ("Android" on standalone devices). */
		FName RuntimeType;
	};
}


/**
 * Which devices and runtimes a config entry applies to. Every field that is set must match, and an empty field matches
 * anything. (A set field never matches a device or runtime that isn't known.)
 */
USTRUCT(BlueprintType)
struct DRSXRGAME_API FDrsXrConfigLookupKey
{
	GENERATED_BODY()

	virtual ~FDrsXrConfigLookupKey() = default;

	/** Matches a headset whose device name contains any of these case-insensitive keywords (e.g. "Quest"). Empty matches any headset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	TArray<FString> DeviceNameKeywords;

	/** Matches any of these OpenXR runtimes. Standalone devices count as Android. Empty matches any runtime. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (GetOptions = "DrsXrArbiter.DrsXrArbiterSettings.GetXrRuntimeOptions"))
	TArray<FName> RuntimeTypes;

	bool Matches(const Drs::XrGame::Config::FLookupQuery& query) const;
	
	virtual bool IsEmpty() const;

#if WITH_EDITOR
	/** Warns about values that are ignored or can never match. */
	virtual void Validate(const FText& entryLabel, FDataValidationContext& context) const;
#endif
};


namespace Drs::XrGame::Config
{
	/**
	 * Returns the first entry whose key matches the query, or null. Entries match in order, so an entry with an empty key
	 * belongs at the end, as the default.
	 */
	template <typename EntryType, typename QueryType>
	const EntryType* FindFirstEntry(const TArray<EntryType>& entries, const QueryType& query)
	{
		return entries.FindByPredicate([&query](const EntryType& entry) { return entry.Key.Matches(query); });
	}

	/** Given a set of strings, returns whether any are non-empty. (Empty strings in a key are ignored during matching.) */
	DRSXRGAME_API bool HasNonEmptyString(const TArray<FString>& strings);
	
	/** Given a set of names, returns whether any are non-empty. (Names with value 'None' are ignored during matching.) */
	DRSXRGAME_API bool HasNonEmptyName(const TArray<FName>& names);

#if WITH_EDITOR
	/** Warns about an entry that can never be used, or whose key has values that are ignored. */
	DRSXRGAME_API void ValidateEntry(int32 index, int32 entryCount, const FString& description, const FDrsXrConfigLookupKey& key, FDataValidationContext& context);

	/** Validates every entry of a lookup. */
	template <typename EntryType>
	void ValidateEntries(const TArray<EntryType>& entries, FDataValidationContext& context)
	{
		for (int32 index = 0; index < entries.Num(); ++index)
		{
			ValidateEntry(index, entries.Num(), entries[index].Description, entries[index].Key, context);
		}
	}
#endif
}
