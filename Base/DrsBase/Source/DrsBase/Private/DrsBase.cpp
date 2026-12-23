// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsBase/DrsBase.h"

#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogDrsBase);

// Keep this module free of startup code, with static data only. DrsXrArbiter, for example, imports the DLL at the
// EarliestPossible loading phase, before the module manager has started the module.
IMPLEMENT_MODULE(FDefaultModuleImpl, DrsBase)
