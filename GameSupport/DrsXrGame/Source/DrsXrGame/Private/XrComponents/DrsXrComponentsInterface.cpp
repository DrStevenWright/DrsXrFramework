// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsXrComponentsInterface.h"

#include "Camera/CameraComponent.h"
#include "DrsBase/Utils/DrsEnumToString.h"
#include "DrsInput/MotionController/DrsMotionControllerInputComponent.h"
#include "DrsXrGame/XrComponents/DrsAimPoseComponent.h"
#include "DrsXrGame/XrComponents/DrsBodyComponent.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsXrMotionControllerComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrComponentsInterface)


namespace
{
	void RequireComponent(const UObject* component, const TCHAR* name, FDrsXrComponents::FErrors& outErrors)
	{
		if (!component)
		{
			outErrors.Missing.Add(name);
		}
	}
	
	void RequireAttachment(const USceneComponent* component, const USceneComponent* parent, FDrsXrComponents::FErrors& outErrors)
	{
		if (component && parent && component->GetAttachParent() != parent)
		{
			outErrors.BadAttachment.Add(FString::Printf(TEXT("%s to %s"), *component->GetName(), *parent->GetName()));
		}
	}
	
	void AddErrorGroup(TArray<FString>& errorGroups, const FString& label, const TArray<FString>& names)
	{
		if (!names.IsEmpty())
		{
			const FString joined = FString::Join(names, TEXT(", "));
			errorGroups.Add(label.IsEmpty() ? joined : FString::Printf(TEXT("%s: %s"), *label, *joined));
		}
	}
	
	void AddError(TArray<FString>& errors, const TCHAR* heading, const TArray<FString>& errorGroups)
	{
		if (!errorGroups.IsEmpty())
		{
			errors.Add(FString::Printf(TEXT("%s: %s"), heading, *FString::Join(errorGroups, TEXT("; "))));
		}
	}
}

bool FDrsXrComponents::ValidateHand(const EDrsHand hand, FErrors& outErrors) const
{
	const FDrsXrHandComponents& components = GetHand(hand);
	
	RequireComponent(components.MotionController, TEXT("motion controller"), outErrors);
	RequireComponent(components.HandMesh, TEXT("hand mesh"), outErrors);
	RequireComponent(components.PointerAim, TEXT("pointer aim"), outErrors);
	RequireComponent(components.Palm, TEXT("palm"), outErrors);
	RequireComponent(components.Wrist, TEXT("wrist"), outErrors);
	RequireComponent(components.Fingertip, TEXT("fingertip"), outErrors);
	RequireComponent(components.MotionInput, TEXT("motion input"), outErrors);
	
	RequireAttachment(components.MotionController, TrackingOrigin, outErrors);
	RequireAttachment(components.HandMesh, components.MotionController, outErrors);
	RequireAttachment(components.PointerAim, components.HandMesh, outErrors);
	
	if (components.MotionController && components.MotionController->GetHand() != hand)
	{
		outErrors.BadHand.Add(*components.MotionController->GetName());
	}

	if (components.HandMesh && components.HandMesh->GetHand() != hand)
	{
		outErrors.BadHand.Add(*components.HandMesh->GetName());
	}

	if (components.PointerAim && components.PointerAim->GetHand() != hand)
	{
		outErrors.BadHand.Add(*components.PointerAim->GetName());
	}
	
	if (components.MotionInput && components.MotionInput->GetHand() != hand)
	{
		outErrors.BadHand.Add(*components.MotionInput->GetName());
	}
	
	return outErrors.IsEmpty();
}

bool FDrsXrComponents::Validate(FString& outErrors) const
{
	// Collect errors in the pawn configuration.
	FErrors errors;
	TArray<FString> missingComponentGroups;
	TArray<FString> misattachedComponentGroups;
	TArray<FString> wrongHandGroups;
	
	// One-off components
	RequireComponent(TrackingOrigin, TEXT("tracking origin"), errors);
	RequireComponent(Camera, TEXT("camera"), errors);
	RequireComponent(Body, TEXT("body"), errors);
	RequireAttachment(Camera, TrackingOrigin, errors);
	RequireAttachment(Body, TrackingOrigin, errors);
	AddErrorGroup(missingComponentGroups, FString(), errors.Missing);
	AddErrorGroup(misattachedComponentGroups, FString(), errors.BadAttachment);
	
	// Per-hand components
	for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
	{
		FErrors handErrors;
		if (!ValidateHand(hand, handErrors))
		{
			const FString handName = Drs::EnumToString(hand);
			AddErrorGroup(missingComponentGroups, handName, handErrors.Missing);
			AddErrorGroup(misattachedComponentGroups, handName, handErrors.BadAttachment);
			AddErrorGroup(wrongHandGroups, handName, handErrors.BadHand);
		}
	}

	// Compile error report.
	TArray<FString> messages;
	AddError(messages, TEXT("Missing components"), missingComponentGroups);
	AddError(messages, TEXT("Bad attachments"), misattachedComponentGroups);
	AddError(messages, TEXT("Bad hand assignment"), wrongHandGroups);
	outErrors = FString::Join(messages, TEXT(". "));
	
	return messages.IsEmpty();
}
