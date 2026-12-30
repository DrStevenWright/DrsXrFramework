// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrPassthrough/DrsXrPassthroughSubsystem.h"
#include "DrsXrPassthroughBackend.h"
#include "Modules/ModuleManager.h"

using Drs::XrPassthrough::FXrPassthroughBackend;

DEFINE_LOG_CATEGORY(LogDrsXrPassthrough);

namespace
{
	/** Owns the passthrough backend, which is created at PostConfigInit so that it registers before OpenXR starts. */
	class FDrsXrPassthroughModule : public IModuleInterface
	{
	public:
		virtual void StartupModule() override
		{
			PassthroughBackend = MakeUnique<FXrPassthroughBackend>();
		}

		virtual void ShutdownModule() override
		{
			PassthroughBackend.Reset();
		}

		FXrPassthroughBackend* GetPassthroughBackend() const { return PassthroughBackend.Get(); }

	private:
		TUniquePtr<FXrPassthroughBackend> PassthroughBackend;
	};
}

IMPLEMENT_MODULE(FDrsXrPassthroughModule, DrsXrPassthrough)

FXrPassthroughBackend* Drs::XrPassthrough::GetPassthroughBackend()
{
	const FDrsXrPassthroughModule* module = FModuleManager::GetModulePtr<FDrsXrPassthroughModule>(TEXT("DrsXrPassthrough"));
	return module ? module->GetPassthroughBackend() : nullptr;
}
