// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsInput/DrsInputLog.h"
#include "DrsInput/MotionController/DrsMotionControllerKeys.h"
#include "DrsInput/TrackedHand/DrsTrackedHandKeys.h"
#include "Modules/ModuleInterface.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogDrsInput)

class FDrsInputModule : public IModuleInterface
{
public:

	virtual void StartupModule() override
	{
		// Here, at the PreDefault phase, so that the keys exist before any asset that maps them loads.
		Drs::Input::RegisterMotionControllerKeys();
		Drs::Input::RegisterTrackedHandKeys();
	}

	virtual void ShutdownModule() override
	{
		Drs::Input::UnregisterTrackedHandKeys();
		Drs::Input::UnregisterMotionControllerKeys();
	}
};

IMPLEMENT_MODULE(FDrsInputModule, DrsInput)
