// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsMathUtils/DrsMathUtils.h"

#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogDrsMathUtils);

IMPLEMENT_MODULE(FDefaultModuleImpl, DrsMathUtils)

FQuat Drs::Math::ToYawOnly(const FQuat& rotation)
{
	return FRotator(0.0, rotation.Rotator().Yaw, 0.0).Quaternion();
}
