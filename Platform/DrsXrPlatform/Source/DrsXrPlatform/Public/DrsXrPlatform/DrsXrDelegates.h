// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Delegates/Delegate.h"
#include "DrsXrPlatform/Controller/DrsXrControllerType.h"

namespace Drs::XrPlatform
{
	/** Native events for local XR device state changes. */
	class DRSXRPLATFORM_API FXrDelegates
	{
	public:
		/** The HMD was put on or taken off. */
		using FHmdWornStateChanged = TMulticastDelegate<void(bool isWorn)>;
		static FHmdWornStateChanged OnHmdWornStateChanged;

		/** The system menu was opened or closed. */
		using FSystemMenuStateChanged = TMulticastDelegate<void(bool isSystemMenuOpen)>;
		static FSystemMenuStateChanged OnSystemMenuStateChanged;

		/** The app gained or lost XR focus (the HMD was taken off, or the system menu opened or closed). */
		using FFocusStateChanged = TMulticastDelegate<void(bool hasFocus)>;
		static FFocusStateChanged OnXrFocusStateChanged;

		/** The controller type was first identified, or changed (including between physical controllers and tracked hands). */
		using FControllerTypeChanged = TMulticastDelegate<void(const FDrsXrControllerType& controllerType)>;
		static FControllerTypeChanged OnControllerTypeChanged;
	};
}
