// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"

#include "DrsXrControllerType.generated.h"

/** How a hand is controlled (i.e. by a physical motion controller or as a tracked hand). */
UENUM(BlueprintType)
enum class EDrsXrControllerMode : uint8
{
	/** Not known yet (e.g. before the runtime reports an interaction profile). */
	Unknown,
	PhysicalController,
	TrackedHand,
};

/** The local controller state of one hand. */
USTRUCT(BlueprintType)
struct DRSXRPLATFORM_API FDrsXrControllerState
{
	GENERATED_BODY()

	/** The hand's current OpenXR interaction profile. Do not use this to identify the headset model, because it may
	 * be emulating the controllers of a different headset. */
	UPROPERTY(BlueprintReadOnly, Category = "XR")
	FString ProfilePath;

	/** The last interaction profile of a physical motion controller, if any. Do not use this to identify the headset model,
	 * because it may be emulating the controllers of a different headset. */
	UPROPERTY(BlueprintReadOnly, Category = "XR")
	FString PhysicalControllerProfilePath;
	
	/** The reported controller mode (as decided by DrsXrControllerMonitor). */
	UPROPERTY(BlueprintReadOnly, Category = "XR")
	EDrsXrControllerMode Mode = EDrsXrControllerMode::PhysicalController;

	bool operator==(const FDrsXrControllerState& other) const { return ProfilePath == other.ProfilePath && PhysicalControllerProfilePath == other.PhysicalControllerProfilePath && Mode == other.Mode; }
	bool operator!=(const FDrsXrControllerState& other) const { return !(*this == other); }
};

/** The local controller states of both hands. */
USTRUCT(BlueprintType)
struct DRSXRPLATFORM_API FDrsXrControllerType
{
	GENERATED_BODY()

	bool IsValid() const { return !DeviceName.IsNone(); }

	const FDrsXrControllerState& GetHand(EDrsHand hand) const	{ return (hand == EDrsHand::Left) ? Left : Right; }
	bool IsTrackedHand(EDrsHand hand) const						{ return GetHand(hand).Mode == EDrsXrControllerMode::TrackedHand; }
	bool HasPhysicalControllerProfile(EDrsHand hand) const		{ return !GetHand(hand).PhysicalControllerProfilePath.IsEmpty(); }

	bool operator==(const FDrsXrControllerType& other) const	{ return DeviceName == other.DeviceName && Left == other.Left && Right == other.Right; }
	bool operator!=(const FDrsXrControllerType& other) const	{ return !(*this == other); }

	FString ToString() const;

	/** The HMD device name, which tells apart models that share a controller type (e.g. Quest 2 and Quest 3). */
	UPROPERTY(BlueprintReadOnly, Category = "XR")
	FName DeviceName = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "XR")
	FDrsXrControllerState Left;

	UPROPERTY(BlueprintReadOnly, Category = "XR")
	FDrsXrControllerState Right;
};

namespace Drs::XrInteractionProfiles
{
	/** The controller mode an interaction profile path indicates. */
	DRSXRPLATFORM_API EDrsXrControllerMode DetermineControllerMode(const FString& profile);
}
