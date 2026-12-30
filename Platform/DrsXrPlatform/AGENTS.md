# DrsXrPlatform

The XR platform API over OpenXR, the XR arbiter and passthrough. Startup order matters: `DrsXrArbiter` starts at `EarliestPossible` and selects the desktop OpenXR runtime, OpenXR creates its instance at `PostConfigInit`, and the arbiter picks the vendor plugin at the same phase, once config is ready. `DrsXrPlatform` and `DrsXrPassthrough` load at `PostConfigInit`, because their OpenXR extension plugins must register before engine subsystems exist.

## Vendor plugins

- **Behave the same with or without a vendor plugin,** and rely on no patches in one. Always make DRS's own extension requests and reads, since duplicates are harmless.
- **Check the extension, not the plugin.** Over SteamVR a Meta headset still makes the arbiter pick Meta, but no Meta extension is offered.
- **PICO controllers** come from the engine's own PICO Controller plugin, which the `.uplugin` enables. It is not a vendor plugin, and does nothing on a runtime without its extension.

## XR arbiter

`DrsXrArbiter` chooses the desktop OpenXR runtime, and which vendor plugin's modules load. **Read [`XrArbiter.md`](../../AgentDocs/DrsXrPlatform/XrArbiter.md) before changing** the `DrsXrArbiter` module, `Config/DefaultDrsXrPlatform.ini`, or how a vendor plugin is integrated.

- **Add a vendor or a desktop runtime in config, not in code:** the tables are in `Config/DefaultDrsXrPlatform.ini`.
- **Vendor shaders need an unarbitrated mapping.** A vendor module's global shaders register as soon as its DLL loads, which happens whenever another module links it, even if the arbiter never starts it; without the shader directory mapping, the editor then fails fatally at startup. So an integrated vendor plugin needs an unarbitrated module that maps its shader directory at `PostConfigInit`, and its own mapping must skip a directory that is already mapped.

## Device state and API

- **Higher layers call `UDrsXrPlatformLibrary`,** not the engine's XR APIs, so that vendor and runtime details stay here. Servers and commandlets have no device state, and get defaults.
- **Keep the device state in the module** (`FDrsXrPlatformModule`), not in a subsystem, since its extension plugins must register before subsystems exist.
- **A query for one hand's data takes `EDrsHand`.** A yes/no state query takes a mask, and is true only when every hand in it matches (false for `None`). If an "any hand" query is needed, add a separate function.

### XR mode

`UDrsXrPlatformLibrary::IsXrMode` means that a headset is connected and the user intends to use it.

- **In the editor** it is true only in a VR Preview session. **In a game** it is decided once, at `OnPostEngineInit`, and never changes.
- **Before a session, use `Drs::XrPlatform::IsXrDisabledByCommandLine()`,** as code that runs at `PostConfigInit` must. Asking for the XR mode before `OnPostEngineInit` hits an `ensure`.

### Hand tracking

- **Read the hand tracking setting with `UDrsXrPlatformSettings::ParseHandTrackingSupport()`,** never `GetDefault`, which crashes in code that OpenXR calls early.
- **`FXrHandExtensions` and `FXrDeviceExtensions` don't use each other.** `FXrControllerTracker` builds on the hand extensions, and `FXrControllerMonitor` takes an `IXrControllerSource`, so that tests can drive it without a headset.

## Android manifest

- **Put manifest entries for every vendor in `DrsXrPlatform_UPL.xml`,** each inside a condition for its platform, not in another UPL.
- **A vendor plugin must not set this file's meta-data,** which would fail the Android build. The comment at the top of the file says how MetaXR and PICOOpenXR are kept from it.

## Passthrough

- `UDrsXrPassthroughSubsystem` turns passthrough on and off through requests and suspensions. It is compiled in only on Android (`DRS_PASSTHROUGH_SUPPORTED`).
- **It needs `r.Mobile.PropagateAlpha=1` and `xr.OpenXRInvertAlpha=True`** in the host project's config, and reports passthrough as unsupported without both.
