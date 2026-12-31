// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrArbiter/DrsXrArbiter.h"

#include "Dom/JsonObject.h"
#include "DrsBase/DrsLog.h"
#include "DrsXrArbiter/DrsXrConfigText.h"
#include "DrsXrRuntimeProbe.h"
#include "DrsXrRuntimeSelection.h"
#include "Engine/Engine.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#if WITH_EDITOR
#include "Editor.h"
#endif
#if PLATFORM_ANDROID
#include "Android/AndroidPlatformMisc.h"
#include <sys/system_properties.h>
#endif

using Drs::XrArbiter::FConfigText;

DEFINE_LOG_CATEGORY(LogDrsXrArbiter);

namespace Drs::XrArbiter
{
	// Before the shared state below, which uses it (initialisation follows the order of definition).
	const FName AndroidRuntime(TEXT("Android"));
}

namespace
{
	// The arbiter settings have a config file of their own, so that a project can override them. The plugin's
	// DefaultDrsXrPlatform.ini holds the defaults, and a project changes them in its own file of the same name.
	// (If the defaults were in the plugin's Game.ini instead, they would win over the project's DefaultGame.ini,
	// because Unreal applies a plugin's Game.ini after the project's.)
	namespace Config
	{
		const TCHAR* SettingsName = TEXT("DrsXrPlatform");
		const TCHAR* ProjectSettingsSection = TEXT("/Script/DrsXrArbiter.DrsXrArbiterSettings");
		const TCHAR* ProjectOverrideProperty = TEXT("XrArbiterProjectOverride");
		const TCHAR* VendorsProperty = TEXT("Vendors");
		const TCHAR* RuntimesProperty = TEXT("Runtimes");
		const TCHAR* RuntimePriorityProperty = TEXT("RuntimePriority");
		const TCHAR* EditorSettingsSection = TEXT("/Script/DrsXrPlatformEditor.DrsXrArbiterEditorSettings");
		const TCHAR* EditorOverrideProperty = TEXT("XrArbiterEditorOverride");
		const TCHAR* ArbitratedLoadingPhaseKey = TEXT("ArbitratedLoadingPhase");
		const TCHAR* ArbitratedXrPluginKey = TEXT("ArbitratedXrPlugin");
	}

	// Shared state. The vendor is decided once, at PostConfigInit.
	TOptional<FName> CurrentPluginType;
	TSet<FName> ArbitratedPluginTypes; // The vendors whose modules are integrated with the arbiter.
	bool bLoadAllPluginTypes = false; // Commandlets load every vendor's modules, so that everything cooks.
	FName SelectedRuntime = PLATFORM_ANDROID ? Drs::XrArbiter::AndroidRuntime : NAME_None;
	FName SelectedRuntimeVendor;

	const TPair<const TCHAR*, EDrsXrManifestLocator> LocatorNames[] =
	{
		{ TEXT("EnvironmentVariable"), EDrsXrManifestLocator::EnvironmentVariable },
		{ TEXT("UriHandler"), EDrsXrManifestLocator::UriHandler },
		{ TEXT("SteamLibrary"), EDrsXrManifestLocator::SteamLibrary },
		{ TEXT("ProgramFiles"), EDrsXrManifestLocator::ProgramFiles },
		{ TEXT("RegisteredRuntime"), EDrsXrManifestLocator::RegisteredRuntime },
	};

	bool IsArbitrationDecided() { return CurrentPluginType.IsSet() || bLoadAllPluginTypes; }

	/** The enum's value for a name in a table; reflection isn't available when the tables are read. */
	template <typename TEnum, int32 Count>
	TOptional<TEnum> FromName(const TPair<const TCHAR*, TEnum> (&names)[Count], const FString& name)
	{
		for (const TPair<const TCHAR*, TEnum>& entry : names)
		{
			if (name.Equals(entry.Key, ESearchCase::IgnoreCase))
			{
				return entry.Value;
			}
		}

		return {};
	}

	FDrsXrManifestLocator ParseLocator(const FConfigText& text)
	{
		FDrsXrManifestLocator locator;
		const FString locatorName = text.GetString(TEXT("Locator"));
		locator.Locator = FromName(LocatorNames, locatorName).Get(EDrsXrManifestLocator::Invalid);
		DRS_CLOG(locator.Locator == EDrsXrManifestLocator::Invalid, LogDrsXrArbiter, Warning, "Unknown manifest locator '%s'.", *locatorName);
		locator.Name = text.GetString(TEXT("Name"));
		locator.Path = text.GetString(TEXT("Path"));
		return locator;
	}

	/** Reads a module's original loading phase, ignoring any trailing note ("PostConfigInit (Note: ...)"). */
	ELoadingPhase::Type ParseOriginalLoadingPhase(const FString& value)
	{
		FString token = value.TrimStartAndEnd();
		int32 separatorIndex = INDEX_NONE;
		if (token.FindChar(TEXT(' '), separatorIndex))
		{
			token.LeftInline(separatorIndex);
		}

		return ELoadingPhase::FromString(*token);
	}

	/**
	 * Parses a vendor name read from config or the command line. A name that isn't in the vendor table is still returned,
	 * with a warning.
	 */
	FName ParseVendorName(const FString& value, const TCHAR* sourceName)
	{
		const FString trimmed = value.TrimStartAndEnd().TrimQuotes();
		if (trimmed.IsEmpty() || trimmed.Equals(TEXT("None"), ESearchCase::IgnoreCase))
		{
			return NAME_None;
		}

		const FName vendorId(*trimmed);
		DRS_CLOG(Drs::XrArbiter::FindVendor(vendorId) == nullptr, LogDrsXrArbiter, Warning, "%s names the vendor '%s', which is not in the vendor table.", sourceName, *trimmed);
		return vendorId;
	}

	/** The config file that holds the arbiter's settings. */
	FString GetSettingsFilename()
	{
		return GConfig ? GConfig->GetConfigFilename(Config::SettingsName) : FString();
	}

	/** Reads a vendor from config. Only a vendor other than 'None' counts as set. */
	bool GetPluginTypeFromConfig(const TCHAR* section, const TCHAR* property, const FString& filename, const TCHAR* sourceName, FName& outPluginType)
	{
		FString value;
		if (GConfig && GConfig->GetString(section, property, value, filename))
		{
			const FName vendorId = ParseVendorName(value, sourceName);
			if (!vendorId.IsNone())
			{
				DRS_LOG(LogDrsXrArbiter, Log, "XR plugin from %s: '%s'.", sourceName, *vendorId.ToString());
				outPluginType = vendorId;

				return true;
			}
		}

		return false;
	}

	bool GetPluginTypeFromCommandLine(FName& outPluginType)
	{
		FString argument;
		if (FParse::Value(FCommandLine::Get(), TEXT("XrPlugin="), argument))
		{
			// 'None' may be given, to load no vendor modules.
			outPluginType = ParseVendorName(argument, TEXT("-XrPlugin="));
			DRS_LOG(LogDrsXrArbiter, Log, "XR plugin from the command line: '%s'.", *outPluginType.ToString());

			return true;
		}

		return false;
	}

	bool GetPluginTypeFromProjectOverride(FName& outPluginType)
	{
		return GetPluginTypeFromConfig(Config::ProjectSettingsSection, Config::ProjectOverrideProperty, GetSettingsFilename(), TEXT("The project override"), outPluginType);
	}

	bool GetPluginTypeFromEditorSettings(FName& outPluginType)
	{
#if WITH_EDITOR
		return GetPluginTypeFromConfig(Config::EditorSettingsSection, Config::EditorOverrideProperty, GEditorSettingsIni, TEXT("The editor setting"), outPluginType);
#else
		return false;
#endif
	}

	bool GetPluginTypeFromIdentities(const TArray<FString>& identities, FName& outPluginType)
	{
		const FName vendorId = Drs::XrArbiter::MatchVendor(Drs::XrArbiter::GetVendors(), identities);
		if (vendorId.IsNone())
		{
			return false;
		}

		outPluginType = vendorId;

		return true;
	}

#if PLATFORM_ANDROID
	FString GetAndroidSystemProperty(const char* name)
	{
		char value[PROP_VALUE_MAX] = {};
		__system_property_get(name, value);
		return UTF8_TO_TCHAR(value);
	}
#endif

	bool GetPluginTypeFromAndroidDevice(FName& outPluginType)
	{
#if PLATFORM_ANDROID
		// Quest reports brand "oculus" and manufacturer "Oculus". There is no device name on Android before the HMD is up.
		const FString brand = GetAndroidSystemProperty("ro.product.brand");
		const FString manufacturer = FAndroidMisc::GetDeviceMake();
		DRS_LOG(LogDrsXrArbiter, Log, "Choosing the XR plugin for device brand '%s', manufacturer '%s'.", *brand, *manufacturer);
		return GetPluginTypeFromIdentities({ brand, manufacturer }, outPluginType);
#else
		return false;
#endif
	}

	bool GetPluginTypeFromXrRuntime(FName& outPluginType)
	{
		// On desktop the selected runtime usually implies the vendor. Multi-vendor runtimes such as SteamVR name none, so
		// the runtime probe decides.
		const FName vendorId = Drs::XrArbiter::GetXrRuntimeVendor();
		if (vendorId.IsNone())
		{
			return false;
		}

		DRS_LOG(LogDrsXrArbiter, Log, "Choosing the XR plugin '%s' from the OpenXR runtime '%s'.", *vendorId.ToString(), *Drs::XrArbiter::GetXrRuntimeType().ToString());
		outPluginType = vendorId;

		return true;
	}

	bool GetPluginTypeFromRuntimeProbe(FName& outPluginType)
	{
		// The last step, for when nothing else identifies the hardware. In other words, the runtime names no vendor
		// (e.g. SteamVR), none was selected or, on Android, the device brand matches no known vendor. This runs at
		// PostConfigInit, so that the chosen vendor's modules still get their OpenXR extensions (which they wouldn't if
		// we waited until after PostConfigInit and queried the device name from the engine's own OpenXR instance).
		// Its answer is final. A probe that finds no headset (e.g. no instance, or no system) chooses no vendor.
		if (FParse::Param(FCommandLine::Get(), TEXT("noHMD")))
		{
			return false;
		}

		const TOptional<Drs::XrArbiter::FXrRuntimeProbe>& probe = Drs::XrArbiter::ProbeXrRuntime();
		const FName vendorId = Drs::XrArbiter::MatchVendorFromProbe(Drs::XrArbiter::GetVendors(), probe);
		if (vendorId.IsNone())
		{
			DRS_CLOG(probe.IsSet() && !probe->SystemName.IsEmpty(), LogDrsXrArbiter, Log, "The runtime probe's system '%s' matches no vendor.", *probe->SystemName);
			DRS_CLOG(!probe.IsSet() || probe->SystemName.IsEmpty(), LogDrsXrArbiter, Log, "The runtime probe found no headset, so no vendor plugin is chosen.");

			return false;
		}

		DRS_LOG(LogDrsXrArbiter, Log, "Choosing the XR plugin '%s' from the runtime probe.", *vendorId.ToString());
		outPluginType = vendorId;

		return true;
	}

	FName ChoosePluginTypeForMobileDevice()
	{
		FName pluginType;
		if (GetPluginTypeFromProjectOverride(pluginType) || GetPluginTypeFromAndroidDevice(pluginType) || GetPluginTypeFromRuntimeProbe(pluginType))
		{
			return pluginType;
		}

		return NAME_None;
	}

	FName ChoosePluginTypeForTetheredDevice()
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("noHMD")))
		{
			return NAME_None;
		}

		FName pluginType;
		if (GetPluginTypeFromCommandLine(pluginType)
			|| GetPluginTypeFromProjectOverride(pluginType)
			|| GetPluginTypeFromXrRuntime(pluginType)
			|| GetPluginTypeFromRuntimeProbe(pluginType))
		{
			return pluginType;
		}

		return NAME_None;
	}

	FName ChoosePluginTypeForEditor()
	{
		FName pluginType;
		if (GetPluginTypeFromEditorSettings(pluginType)
			|| GetPluginTypeFromProjectOverride(pluginType)
			|| GetPluginTypeFromXrRuntime(pluginType)
			|| GetPluginTypeFromRuntimeProbe(pluginType))
		{
			return pluginType;
		}

		return NAME_None;
	}

	/**
	 * Selects the desktop OpenXR runtime at startup, then loads the modules of the selected vendor plugin type. Opted-in
	 * modules have LoadingPhase 'None' in their descriptor, their real phase in ArbitratedLoadingPhase, and their type in
	 * ArbitratedXrPlugin (on the module or the plugin).
	 */
	class FDrsXrArbiterModule : public IModuleInterface
	{
	public:
		virtual void StartupModule() override
		{
			// Before OpenXR creates its instance at PostConfigInit. Runtime and plugin are chosen independently.
			Drs::XrRuntime::SelectRuntime();

			BuildConfigurations();

			if (Configurations.IsEmpty())
			{
				// Nothing to arbitrate: every vendor plugin loads as normal.
				DRS_LOG(LogDrsXrArbiter, Log, "No vendor plugin is integrated with the arbiter; vendor plugins load as normal.");

				return;
			}

			LoadingPhaseCompleteHandle = IPluginManager::Get().OnLoadingPhaseComplete().AddLambda([this](ELoadingPhase::Type loadingPhase, bool)
			{
				OnLoadingPhaseComplete(loadingPhase);
			});
		}

		virtual void ShutdownModule() override
		{
			IPluginManager::Get().OnLoadingPhaseComplete().Remove(LoadingPhaseCompleteHandle);
		}

	private:
		void BuildConfigurations()
		{
			Configurations.Empty();
			ArbitratedPluginTypes.Empty();

			for (const TSharedRef<IPlugin>& plugin : IPluginManager::Get().GetEnabledPlugins())
			{
				if (plugin->GetDescriptor().Modules.ContainsByPredicate([](const FModuleDescriptor& module) { return module.LoadingPhase == ELoadingPhase::None; }))
				{
					AddArbitratedModules(plugin.Get());
				}
			}
		}

		void AddArbitratedModules(const IPlugin& plugin)
		{
			// The engine's parsed descriptor drops keys it does not know, so read the raw json for the arbitration keys.
			const FString& descriptorFileName = plugin.GetDescriptorFileName();
			FString descriptorJson;
			if (!FFileHelper::LoadFileToString(descriptorJson, *descriptorFileName))
			{
				DRS_LOG(LogDrsXrArbiter, Error, "Failed to read plugin descriptor '%s'.", *descriptorFileName);
				return;
			}

			const TArray<Drs::XrArbiter::FXrArbitratedModule> modules = Drs::XrArbiter::ParseArbitratedModules(descriptorJson, plugin.GetName());
			for (const Drs::XrArbiter::FXrArbitratedModule& module : modules)
			{
				Configurations.FindOrAdd(module.Vendor).Add(module);
				ArbitratedPluginTypes.Add(module.Vendor);
			}

			DRS_CLOG(!modules.IsEmpty(), LogDrsXrArbiter, Log, "Arbitrating %d module(s) of %s %s.", modules.Num(), *plugin.GetName(), *plugin.GetDescriptor().VersionName);
		}

		void OnLoadingPhaseComplete(ELoadingPhase::Type loadingPhase)
		{
			if (IsRunningDedicatedServer())
			{
				return; // Servers load no vendor XR modules.
			}

			// The vendor is decided at PostConfigInit (commandlets at once), and no arbitrated module loads earlier, so no
			// phase is ever missed.
			ChoosePluginType(loadingPhase);

			if (IsArbitrationDecided())
			{
				LoadModules(loadingPhase);
			}
		}

		void ChoosePluginType(ELoadingPhase::Type loadingPhase)
		{
			if (IsArbitrationDecided())
			{
				return;
			}

			if (IsRunningCommandlet())
			{
				DRS_LOG(LogDrsXrArbiter, Log, "Selecting every vendor XR plugin for the commandlet.");
				bLoadAllPluginTypes = true;

				return;
			}

			if (loadingPhase < ELoadingPhase::PostConfigInit)
			{
				return; // Config is not ready yet.
			}

#if PLATFORM_ANDROID
			CurrentPluginType = ChoosePluginTypeForMobileDevice();
#else
			CurrentPluginType = GIsEditor ? ChoosePluginTypeForEditor() : ChoosePluginTypeForTetheredDevice();
#endif
			const FName pluginType = CurrentPluginType.GetValue();
			DRS_LOG(LogDrsXrArbiter, Log, "Selected the XR plugin '%s'.", *pluginType.ToString());
			DRS_CLOG(!pluginType.IsNone() && !Configurations.Contains(pluginType), LogDrsXrArbiter, Log, "No arbitrated modules found for the XR plugin '%s'.", *pluginType.ToString());
		}

		void LoadModules(ELoadingPhase::Type loadingPhase)
		{
			TSet<FName> modulesToLoad;
			for (const TPair<FName, TArray<Drs::XrArbiter::FXrArbitratedModule>>& configuration : Configurations)
			{
				if (bLoadAllPluginTypes || configuration.Key == CurrentPluginType.Get(NAME_None))
				{
					for (const Drs::XrArbiter::FXrArbitratedModule& module : configuration.Value)
					{
						if (module.LoadingPhase == loadingPhase)
						{
							modulesToLoad.Add(module.ModuleName);
						}
					}
				}
			}

			if (modulesToLoad.IsEmpty())
			{
				return;
			}

			for (const TSharedRef<IPlugin>& plugin : IPluginManager::Get().GetEnabledPlugins())
			{
				for (const FModuleDescriptor& moduleDescriptor : plugin->GetDescriptor().Modules)
				{
					if (moduleDescriptor.LoadingPhase != ELoadingPhase::None || !modulesToLoad.Contains(moduleDescriptor.Name)
						|| FModuleManager::Get().IsModuleLoaded(moduleDescriptor.Name) || !moduleDescriptor.IsLoadedInCurrentConfiguration())
					{
						continue;
					}

					DRS_LOG(LogDrsXrArbiter, Log, "Loading %s::%s (%s).", *plugin->GetName(), *moduleDescriptor.Name.ToString(), ToString(loadingPhase));
					EModuleLoadResult loadResult;
					FModuleManager::Get().LoadModuleWithFailureReason(moduleDescriptor.Name, loadResult);
					DRS_CLOG(loadResult != EModuleLoadResult::Success, LogDrsXrArbiter, Error, "Failed to load %s::%s.", *plugin->GetName(), *moduleDescriptor.Name.ToString());
				}
			}
		}

		TMap<FName, TArray<Drs::XrArbiter::FXrArbitratedModule>> Configurations;
		FDelegateHandle LoadingPhaseCompleteHandle;
	};
}

IMPLEMENT_MODULE(FDrsXrArbiterModule, DrsXrArbiter)

namespace Drs::XrArbiter
{
	FName GetXrPluginType()
	{
		// Detect the running vendor plugin, whether the arbiter loaded it or the engine did.
		for (const FDrsXrVendor& vendor : GetVendors())
		{
			if (!vendor.MarkerModule.IsNone() && FModuleManager::Get().IsModuleLoaded(vendor.MarkerModule))
			{
				return vendor.Id;
			}
		}

		return NAME_None;
	}

	FName GetArbitratedXrPluginType()
	{
		return CurrentPluginType.Get(NAME_None);
	}

	TArray<FXrArbitratedModule> ParseArbitratedModules(const FString& descriptorJson, const FString& pluginName)
	{
		TArray<FXrArbitratedModule> modules;
		TSharedPtr<FJsonObject> descriptorObject;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(descriptorJson), descriptorObject) || !descriptorObject.IsValid())
		{
			DRS_LOG(LogDrsXrArbiter, Error, "Failed to parse the plugin descriptor of %s.", *pluginName);
			return modules;
		}

		const TArray<TSharedPtr<FJsonValue>>* moduleValues = nullptr;
		if (!descriptorObject->TryGetArrayField(TEXT("Modules"), moduleValues))
		{
			return modules;
		}

		// The plugin's vendor applies to its modules that don't name their own.
		FName pluginTypeForPlugin;
		FString pluginTypeName;
		if (descriptorObject->TryGetStringField(Config::ArbitratedXrPluginKey, pluginTypeName))
		{
			pluginTypeForPlugin = ParseVendorName(pluginTypeName, *pluginName);
		}

		for (const TSharedPtr<FJsonValue>& moduleValue : *moduleValues)
		{
			const TSharedPtr<FJsonObject>* moduleObject = nullptr;
			if (!moduleValue.IsValid() || !moduleValue->TryGetObject(moduleObject))
			{
				continue;
			}

			FString moduleName;
			FString originalPhase;
			if (!(*moduleObject)->TryGetStringField(TEXT("Name"), moduleName) || !(*moduleObject)->TryGetStringField(Config::ArbitratedLoadingPhaseKey, originalPhase))
			{
				continue; // Exempt: not arbitrated.
			}

			FString declaredPhase;
			(*moduleObject)->TryGetStringField(TEXT("LoadingPhase"), declaredPhase);
			if (ELoadingPhase::FromString(*declaredPhase) != ELoadingPhase::None)
			{
				DRS_LOG(LogDrsXrArbiter, Error, "Arbitrated module %s::%s still has a LoadingPhase. Set it to None, or remove %s to exempt the module.", *pluginName, *moduleName, Config::ArbitratedLoadingPhaseKey);
				continue;
			}

			// EarliestPossible could be earlier than the arbiter itself.
			const ELoadingPhase::Type loadingPhase = ParseOriginalLoadingPhase(originalPhase);
			if (loadingPhase == ELoadingPhase::Max || loadingPhase == ELoadingPhase::None || loadingPhase == ELoadingPhase::EarliestPossible)
			{
				DRS_LOG(LogDrsXrArbiter, Error, "%s::%s has the loading phase '%s', which cannot be arbitrated.", *pluginName, *moduleName, *originalPhase);
				continue;
			}

			FName pluginType = pluginTypeForPlugin;
			if ((*moduleObject)->TryGetStringField(Config::ArbitratedXrPluginKey, pluginTypeName))
			{
				pluginType = ParseVendorName(pluginTypeName, *pluginName);
			}

			if (pluginType.IsNone())
			{
				DRS_LOG(LogDrsXrArbiter, Error, "Arbitrated module %s::%s has no vendor. Set %s on the module or its plugin.", *pluginName, *moduleName, Config::ArbitratedXrPluginKey);
				continue;
			}

			DRS_LOG(LogDrsXrArbiter, Verbose, "Arbitrating %s::%s (%s, %s).", *pluginName, *moduleName, ToString(loadingPhase), *pluginType.ToString());
			modules.Add({ FName(*moduleName), loadingPhase, pluginType });
		}

		return modules;
	}

	bool IsXrPluginTypeArbitrated(FName vendorId)
	{
		return ArbitratedPluginTypes.Contains(vendorId);
	}

	FName GetXrPluginOverride(EDrsXrPluginOverrideType& outOverrideType)
	{
		// Only the sources the arbiter's choice uses, in its order: the editor setting in the editor, -XrPlugin= in a
		// desktop game, then the project override. Android uses the project override alone.
		FName pluginType;
		outOverrideType = EDrsXrPluginOverrideType::None;
#if !PLATFORM_ANDROID
		if (GIsEditor)
		{
			if (GetPluginTypeFromEditorSettings(pluginType))
			{
				outOverrideType = EDrsXrPluginOverrideType::EditorSettings;
			}
		}
		else if (GetPluginTypeFromCommandLine(pluginType))
		{
			outOverrideType = EDrsXrPluginOverrideType::CommandLine;
		}
#endif
		if (outOverrideType == EDrsXrPluginOverrideType::None && GetPluginTypeFromProjectOverride(pluginType))
		{
			outOverrideType = EDrsXrPluginOverrideType::ProjectSettings;
		}

		return pluginType;
	}

	FName GetExpectedXrPluginType(const FString& deviceName)
	{
		// Only the hardware, not the runtime or any override.
		FName pluginType;
#if PLATFORM_ANDROID
		GetPluginTypeFromAndroidDevice(pluginType);
#else
		// The caller passes the name, because the HMD module used during arbitration may be unavailable later (e.g. in
		// PIE).
		GetPluginTypeFromIdentities({ deviceName }, pluginType);
#endif
		return pluginType;
	}

	const TArray<FDrsXrVendor>& GetVendors()
	{
		// Read once: GetXrPluginType is called often, and config changes need a restart anyway.
		static const TArray<FDrsXrVendor> vendors = []
		{
			TArray<FString> entries;
			if (GConfig)
			{
				GConfig->GetArray(Config::ProjectSettingsSection, Config::VendorsProperty, entries, GetSettingsFilename());
			}

			return ParseVendors(entries);
		}();

		return vendors;
	}

	const FDrsXrVendor* FindVendor(FName vendorId)
	{
		return GetVendors().FindByPredicate([vendorId](const FDrsXrVendor& vendor) { return vendor.Id == vendorId; });
	}

	TArray<FDrsXrVendor> ParseVendors(const TArray<FString>& entries)
	{
		TArray<FDrsXrVendor> vendors;
		for (const FString& entry : entries)
		{
			const TOptional<FConfigText> text = FConfigText::Parse(entry);
			if (!text.IsSet())
			{
				continue;
			}

			FDrsXrVendor vendor;
			vendor.Id = text->GetName(TEXT("Id"));
			vendor.Keywords = text->GetStrings(TEXT("Keywords"));
			vendor.MarkerModule = text->GetName(TEXT("MarkerModule"));
			if (vendor.IsValid())
			{
				vendors.Add(MoveTemp(vendor));
			}
			else
			{
				DRS_LOG(LogDrsXrArbiter, Warning, "Skipping the vendor entry '%s', which has no Id.", *entry);
			}
		}

		return vendors;
	}

	FName MatchVendor(const TArray<FDrsXrVendor>& vendors, const TArray<FString>& identities)
	{
		for (const FDrsXrVendor& vendor : vendors)
		{
			for (const FString& keyword : vendor.Keywords)
			{
				for (const FString& identity : identities)
				{
					if (!keyword.IsEmpty() && identity.Contains(keyword, ESearchCase::IgnoreCase))
					{
						return vendor.Id;
					}
				}
			}
		}

		return NAME_None;
	}

	FName MatchVendorFromProbe(const TArray<FDrsXrVendor>& vendors, const TOptional<FXrRuntimeProbe>& probe)
	{
		// No system means no headset: the Oculus runtime still creates an instance and names itself without one.
		if (!probe.IsSet() || probe->SystemName.IsEmpty())
		{
			return NAME_None;
		}

		TArray<FString> identities = { probe->SystemName };
		if (!probe->RuntimeName.IsEmpty())
		{
			identities.Add(probe->RuntimeName);
		}

		return MatchVendor(vendors, identities);
	}

	TArray<FDrsXrRuntime> ParseRuntimes(const TArray<FString>& entries)
	{
		TArray<FDrsXrRuntime> runtimes;
		for (const FString& entry : entries)
		{
			const TOptional<FConfigText> text = FConfigText::Parse(entry);
			if (!text.IsSet())
			{
				continue;
			}

			FDrsXrRuntime runtime;
			runtime.Name = text->GetName(TEXT("Name"));
			runtime.Vendor = text->GetName(TEXT("Vendor"));
			for (const FConfigText& locatorText : text->GetItems(TEXT("Manifest")))
			{
				FDrsXrManifestLocator locator = ParseLocator(locatorText);
				if (locator.IsValid())
				{
					runtime.Manifest.Add(MoveTemp(locator));
				}
			}

			runtime.RunningProcesses = text->GetStrings(TEXT("RunningProcesses"));
			if (runtime.IsValid())
			{
				runtimes.Add(MoveTemp(runtime));
			}
			else
			{
				DRS_LOG(LogDrsXrArbiter, Warning, "Skipping the runtime entry '%s', which needs a Name and a valid Manifest.", *entry);
			}
		}

		return runtimes;
	}

	TArray<FDrsXrRuntime> OrderRuntimes(const TArray<FDrsXrRuntime>& runtimes, const TArray<FName>& priority)
	{
		TArray<FDrsXrRuntime> ordered;
		for (const FName runtimeName : priority)
		{
			const FDrsXrRuntime* runtime = runtimes.FindByPredicate([runtimeName](const FDrsXrRuntime& candidate) { return candidate.Name == runtimeName; });
			if (runtime == nullptr)
			{
				DRS_LOG(LogDrsXrArbiter, Warning, "The runtime priority names '%s', which is not in the runtime table.", *runtimeName.ToString());
			}
			else if (!ordered.ContainsByPredicate([runtimeName](const FDrsXrRuntime& candidate) { return candidate.Name == runtimeName; }))
			{
				ordered.Add(*runtime);
			}
		}

		return ordered;
	}

	TArray<FDrsXrRuntime> GetPrioritisedRuntimes()
	{
		TArray<FString> runtimeEntries;
		TArray<FString> priorityEntries;
		if (GConfig)
		{
			const FString filename = GetSettingsFilename();
			GConfig->GetArray(Config::ProjectSettingsSection, Config::RuntimesProperty, runtimeEntries, filename);
			GConfig->GetArray(Config::ProjectSettingsSection, Config::RuntimePriorityProperty, priorityEntries, filename);
		}

		TArray<FName> priority;
		for (const FString& entry : priorityEntries)
		{
			priority.Emplace(*entry.TrimStartAndEnd().TrimQuotes());
		}

		return OrderRuntimes(ParseRuntimes(runtimeEntries), priority);
	}

	const FDrsXrRuntime* ChooseRuntime(const TArray<FDrsXrRuntime>& runtimes,
		TFunctionRef<FString(const FDrsXrRuntime&)> findManifest, TFunctionRef<bool(const FDrsXrRuntime&)> isRunning, FString& outManifest)
	{
		outManifest.Empty();
		for (const FDrsXrRuntime& runtime : runtimes)
		{
			const FString manifest = findManifest(runtime);
			if (!manifest.IsEmpty() && isRunning(runtime))
			{
				outManifest = manifest;
				return &runtime;
			}
		}

		return nullptr;
	}

	void SetXrRuntime(FName runtimeName, FName vendorId)
	{
		SelectedRuntime = runtimeName;
		SelectedRuntimeVendor = vendorId;
	}

	FName GetXrRuntimeType()
	{
		return SelectedRuntime;
	}

	FName GetXrRuntimeVendor()
	{
		return SelectedRuntimeVendor;
	}

}
