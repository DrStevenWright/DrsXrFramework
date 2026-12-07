// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Config/DrsTrackedHandConfig.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsTrackedHandConfig)

const FDrsTrackedHandConfigEntry* UDrsTrackedHandConfigLookup::FindEntry(const Drs::XrGame::Config::FLookupQuery& query) const
{
	return Drs::XrGame::Config::FindFirstEntry(Entries, query);
}

#if WITH_EDITOR
EDataValidationResult UDrsTrackedHandConfigLookup::IsDataValid(FDataValidationContext& context) const
{
	Drs::XrGame::Config::ValidateEntries(Entries, context);
	return Super::IsDataValid(context);
}
#endif
