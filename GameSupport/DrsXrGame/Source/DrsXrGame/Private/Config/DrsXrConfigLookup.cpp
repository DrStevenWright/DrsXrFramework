// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Config/DrsXrConfigLookup.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrConfigLookup)

using Drs::XrGame::Config::FLookupQuery;
using Drs::XrGame::Config::HasNonEmptyString;
using Drs::XrGame::Config::HasNonEmptyName;


bool FDrsXrConfigLookupKey::Matches(const FLookupQuery& query) const
{
	if (HasNonEmptyString(DeviceNameKeywords))
	{
		const bool hasKeyword = DeviceNameKeywords.ContainsByPredicate([&query](const FString& keyword)
		{
			return !keyword.IsEmpty() && query.DeviceName.Contains(keyword, ESearchCase::IgnoreCase);
		});

		if (!hasKeyword)
		{
			return false;
		}
	}

	if (HasNonEmptyName(RuntimeTypes) && (query.RuntimeType.IsNone() || !RuntimeTypes.Contains(query.RuntimeType)))
	{
		return false;
	}

	return true;
}

bool FDrsXrConfigLookupKey::IsEmpty() const
{
	return !HasNonEmptyString(DeviceNameKeywords) && !HasNonEmptyName(RuntimeTypes);
}

bool Drs::XrGame::Config::HasNonEmptyString(const TArray<FString>& strings)
{
	return strings.ContainsByPredicate([](const FString& string) { return !string.IsEmpty(); });
}

bool Drs::XrGame::Config::HasNonEmptyName(const TArray<FName>& names)
{
	return names.ContainsByPredicate([](FName name) { return !name.IsNone(); });
}

#if WITH_EDITOR
void FDrsXrConfigLookupKey::Validate(const FText& entryLabel, FDataValidationContext& context) const
{
	if (DeviceNameKeywords.Contains(FString()))
	{
		context.AddWarning(FText::Format(INVTEXT("{0} has an empty device name keyword, which is ignored."), entryLabel));
	}

	if (RuntimeTypes.Contains(NAME_None))
	{
		context.AddWarning(FText::Format(INVTEXT("{0} has the runtime None, which is ignored."), entryLabel));
	}
}
#endif

#if WITH_EDITOR
void Drs::XrGame::Config::ValidateEntry(int32 index, int32 entryCount, const FString& description, const FDrsXrConfigLookupKey& key, FDataValidationContext& context)
{
	const FText entryLabel = FText::Format(INVTEXT("Entry {0} ('{1}')"), index, FText::FromString(description));
	key.Validate(entryLabel, context);

	if (key.IsEmpty() && index < entryCount - 1)
	{
		context.AddWarning(FText::Format(INVTEXT("{0} matches everything, so the entries after it are never used. Move it to the end."), entryLabel));
	}
}
#endif
