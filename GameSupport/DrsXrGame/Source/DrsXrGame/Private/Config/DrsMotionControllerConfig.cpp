// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Config/DrsMotionControllerConfig.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsMotionControllerConfig)

using Drs::XrConfig::HasNonEmptyString;


//----------------------------------------------------------------------------------------------------------------------
// Key
//----------------------------------------------------------------------------------------------------------------------

bool FDrsMotionControllerConfigKey::Matches(const FQuery& query) const
{
	if (!FDrsXrConfigLookupKey::Matches(query))
	{
		return false;
	}

	if (HasNonEmptyString(InteractionProfiles) && (query.InteractionProfile.IsEmpty() || !InteractionProfiles.Contains(query.InteractionProfile)))
	{
		return false;
	}

	return Drs::Contains(Hands, query.Hand);
}

bool FDrsMotionControllerConfigKey::IsEmpty() const
{
	return FDrsXrConfigLookupKey::IsEmpty() && !HasNonEmptyString(InteractionProfiles) && Hands == EDrsHandMask::Both;
}

EDrsHand FDrsMotionControllerConfigKey::GetAuthoredHand() const
{
	return (Hands == EDrsHandMask::Right) ? EDrsHand::Right : EDrsHand::Left;
}

#if WITH_EDITOR
void FDrsMotionControllerConfigKey::Validate(const FText& entryLabel, FDataValidationContext& context) const
{
	FDrsXrConfigLookupKey::Validate(entryLabel, context);

	if (Hands == EDrsHandMask::None)
	{
		context.AddWarning(FText::Format(INVTEXT("{0} is for neither hand, so it is never used."), entryLabel));
	}

	if (InteractionProfiles.Contains(FString()))
	{
		context.AddWarning(FText::Format(INVTEXT("{0} has an empty interaction profile, which is ignored."), entryLabel));
	}
}
#endif


//----------------------------------------------------------------------------------------------------------------------
// Lookup
//----------------------------------------------------------------------------------------------------------------------

const FDrsMotionControllerConfigEntry* UDrsMotionControllerConfigLookup::FindEntry(const FDrsMotionControllerConfigKey::FQuery& query) const
{
	return Drs::XrConfig::FindFirstEntry(Entries, query);
}

#if WITH_EDITOR
EDataValidationResult UDrsMotionControllerConfigLookup::IsDataValid(FDataValidationContext& context) const
{
	Drs::XrConfig::ValidateEntries(Entries, context);
	return Super::IsDataValid(context);
}
#endif
