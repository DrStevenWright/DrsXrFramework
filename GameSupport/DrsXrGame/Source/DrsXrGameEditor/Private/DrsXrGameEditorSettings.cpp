// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGameEditor/DrsXrGameEditorSettings.h"

#include "DrsXrGame/Hand/DrsHandJointLookup.h"
#include "Sound/SoundBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrGameEditorSettings)

UDrsXrGameEditorSettings::UDrsXrGameEditorSettings()
{
	// Project Settings > DRS > Hand Pose Tools. The sounds and joint lookups are set in the project's config.
	CategoryName = TEXT("DRS");

	CaptureFolder.Path = DefaultCaptureFolder;
}

UDrsHandJointLookup* UDrsXrGameEditorSettings::GetJointLookup(EDrsHand hand) const
{
	return ((hand == EDrsHand::Left) ? LeftJointLookup : RightJointLookup).LoadSynchronous();
}
