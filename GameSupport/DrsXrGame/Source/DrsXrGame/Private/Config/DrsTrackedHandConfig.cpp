// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Config/DrsTrackedHandConfig.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsTrackedHandConfig)

const FDrsTrackedHandConfigEntry* UDrsTrackedHandConfigLookup::FindEntry(const FDrsTrackedHandConfigKey::FQuery& query) const
{
	return Drs::XrConfig::FindFirstEntry(Entries, query);
}

#if WITH_EDITOR
EDataValidationResult UDrsTrackedHandConfigLookup::IsDataValid(FDataValidationContext& context) const
{
	Drs::XrConfig::ValidateEntries(Entries, context);
	return Super::IsDataValid(context);
}
#endif
