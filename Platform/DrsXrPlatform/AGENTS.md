# DrsXrPlatform

The XR platform API over OpenXR, the XR arbiter and passthrough. Startup order matters: `DrsXrArbiter` starts at `EarliestPossible` and selects the desktop OpenXR runtime, OpenXR creates its instance at `PostConfigInit`, and the arbiter picks the vendor plugin at the same phase, once config is ready. `DrsXrPlatform` and `DrsXrMixedReality` load at `PostConfigInit`, because their OpenXR extension plugins must register before engine subsystems exist.

## Vendor plugins

- **Behave the same with or without a vendor plugin,** and rely on no patches in one. Always make DRS's own extension requests and reads, since duplicates are harmless.
- **Check the extension, not the plugin.** Over SteamVR a Meta headset still makes the arbiter pick Meta, but no Meta extension is offered.
- **Keep resuming simultaneous hands and controllers.** MetaXR pauses it at session start, and nothing else resumes it.
- **PICO controllers** come from the engine's own PICO Controller plugin, which the `.uplugin` enables. It is not a vendor plugin, and does nothing on a runtime without its extension.

## XR arbiter

`DrsXrArbiter` chooses the desktop OpenXR runtime, and which vendor plugin's modules load. **Read [`XrArbiter.md`](../../AgentDocs/DrsXrPlatform/XrArbiter.md) before changing** the `DrsXrArbiter` module, `Config/DefaultDrsXrPlatform.ini`, or how a vendor plugin is integrated.

- **Add a vendor or a desktop runtime in config, not in code:** the tables are in `Config/DefaultDrsXrPlatform.ini`.
- **Vendor shaders need an unarbitrated mapping.** A vendor module's global shaders register as soon as its DLL loads, which happens whenever another module links it, even if the arbiter never starts it; without the shader directory mapping, the editor then fails fatally at startup. So an integrated vendor plugin needs an unarbitrated module that maps its shader directory at `PostConfigInit`, and its own mapping must skip a directory that is already mapped.

## Device state and API

- **Higher layers call `UDrsXrPlatformLibrary`,** not the engine's XR APIs, so that vendor and runtime details stay here. Servers and commandlets have no device state, and get defaults.
- **Keep the device state in the module** (`FDrsXrPlatformModule`), not in a subsystem, since its extension plugins must register before subsystems exist.
- **A query for one hand's data takes `EDrsHand`.** A yes/no state query takes a mask, and is true only when every hand in it matches (false for `None`). If an "any hand" query is needed, add a separate function.
- **The system menu counts as open only once the session has been `FOCUSED`,** since a session also passes through `VISIBLE` on start-up.
- **`SetFloorTrackingOrigin()`** asks for OpenXR `LOCAL_FLOOR`, which the runtime may replace with `LOCAL`.
- `Config/Input.ini` sets the OpenXRHandTracking source names that `GetMotionControllerSource` relies on.

### XR mode

`UDrsXrPlatformLibrary::IsXrMode` means that a headset is connected and the user intends to use it.

- **In the editor** it is true only in a VR Preview session. **In a game** it is decided once, at `OnPostEngineInit`, and never changes. `OnStartGameInstance` is too late: it fires after the first map's `BeginPlay`.
- **Before a session, use `Drs::XrPlatform::IsXrDisabledByCommandLine()`,** as code that runs at `PostConfigInit` must. Asking for the XR mode before `OnPostEngineInit` hits an `ensure`.
- **A game that starts outside XR mode shuts XR down,** as `-noHMD` does. Otherwise OpenXR looks for a headset every frame, and could take over one connected later. The editor keeps its XR system, so that a headset connected later works for VR Preview.
- **That happens at `OnPostEngineInit`** because it is broadcast before the `PostEngineInit` modules load, so OpenXRInput hasn't yet stored its raw pointer to the XR system.
- **With no XR system, the HMD and OpenXR extension modular features are unregistered,** in the editor too. Otherwise `FOpenXRHMDModule`'s accessors would try to create an instance on every call.

### Hand tracking

- **Read the hand tracking setting with `UDrsXrPlatformSettings::ParseHandTrackingSupport()`.** OpenXR calls the extension plugins before UObjects can be created, where `GetDefault` crashes.
- **Keep `Config = Engine` on the settings class.** The Android UPL reads it, and UPL can read only the engine's standard config files.
- **`FXrHandExtensions` and `FXrDeviceExtensions` don't use each other.** `FXrControllerTracker` builds on the hand extensions, so it is created after them and destroyed first. `FXrControllerMonitor` takes an `IXrControllerSource`, so that tests can drive it without a headset.
- **The hand interaction profile must be suggested for tracked hands to be seen:** the runtime reports only profiles that the app suggested bindings for.
- **DRS's suggestion for that profile must come last,** since only the last one counts and vendor plugins suggest it too. So suggest it in `OnActionSetAttach`, which the engine calls after every plugin's `AttachActionSets`. The vendors' own bindings for it then read nothing.
- **A runtime rejects a whole suggestion over one path it doesn't support.** Keep the fallbacks: without the microgestures, then with only the pinch value.
- **Release every held gesture** when its action goes inactive, focus is lost or the session ends.
- **`XR_FB_hand_tracking_aim` needs hand trackers of its own,** since the engine's can't carry the aim state. Without the extension (SteamVR), `GetAimPose` falls back to the OpenXR aim pose.
- The structs of `XR_META_simultaneous_hands_and_controllers` are declared under Drs names, because the engine's header lacks them.

## Android manifest

- **Put manifest entries for every vendor in `DrsXrPlatform_UPL.xml`,** each inside a condition for its platform, not in another UPL.
- **Remove each entry before adding it.** UPL files run in an order DRS doesn't control, and the engine already adds some of these.
- **A vendor plugin must not set this file's meta-data.** A later plugin that adds the same name fails the Android build, as meta-data has no check for duplicates. `addFeature` and `addPermission` do, so a later plugin can't override DRS's features and permissions. MetaXR sets its own only from its hand-tracking setting, which a DRS project leaves off, and the PICOOpenXR fork has `DRS:` patches so that it doesn't.
- **Keep the passthrough feature at `android:required="false"`,** so that the store still offers the app to headsets without it.

## Passthrough

- `UDrsXrPassthroughSubsystem` turns passthrough on and off through requests and suspensions. It is compiled in only on Android (`DRS_PASSTHROUGH_SUPPORTED`); the project settings it needs are in [`Docs/ProjectSettings.md`](../../Docs/ProjectSettings.md).
- It is suspended while the `UDrsViewFadeLibrary` fade is opaque, and blending uses the fade's holdout.
