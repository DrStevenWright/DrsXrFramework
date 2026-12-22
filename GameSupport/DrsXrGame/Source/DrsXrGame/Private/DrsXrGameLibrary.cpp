// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsXrGameLibrary.h"

#include "DrsXrGame/DrsXrGameDebug.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrGameLibrary)

bool UDrsXrGameLibrary::IsLocalPawnReady(const UObject* worldContext)
{
	// TO DO: Implement this placeholder!
	return true;
}

EDrsHandTranslucencyMode UDrsXrGameLibrary::GetHandTranslucencyMode()
{
	return Drs::XrGame::GetHandTranslucencyMode();
}
