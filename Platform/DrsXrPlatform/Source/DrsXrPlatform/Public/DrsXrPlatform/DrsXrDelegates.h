// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Delegates/Delegate.h"
#include "DrsXrPlatform/Controller/DrsXrControllerType.h"

// Native events for local XR device state changes.
namespace Drs::XrDelegates
{
	/** The HMD was put on or taken off. */
	using FHmdWornStateChanged = TMulticastDelegate<void(bool isWorn)>;
	extern DRSXRPLATFORM_API FHmdWornStateChanged OnHmdWornStateChanged;

	/** The system menu was opened or closed. */
	using FSystemMenuStateChanged = TMulticastDelegate<void(bool isSystemMenuOpen)>;
	extern DRSXRPLATFORM_API FSystemMenuStateChanged OnSystemMenuStateChanged;

	/** The app gained or lost XR focus (the HMD was taken off, or the system menu opened or closed). */
	using FFocusStateChanged = TMulticastDelegate<void(bool hasFocus)>;
	extern DRSXRPLATFORM_API FFocusStateChanged OnXrFocusStateChanged;

	/** The controller type was first identified, or changed (including between physical controllers and tracked hands). */
	using FControllerTypeChanged = TMulticastDelegate<void(const FDrsXrControllerType& controllerType)>;
	extern DRSXRPLATFORM_API FControllerTypeChanged OnControllerTypeChanged;
}
