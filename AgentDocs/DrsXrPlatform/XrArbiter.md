# XR arbiter

The arbiter makes two independent choices: the desktop OpenXR runtime, and which vendor plugin's modules load, so that competing vendor plugins can be enabled together. Arbitration is optional: a vendor plugin that isn't integrated loads as normal. The comment at the top of `Public/DrsXrArbiter/DrsXrArbiter.h` gives the steps for integrating one.

## Choosing the vendor

The first of these to give an answer decides, at `PostConfigInit`:

| Where | In order |
|---|---|
| Android | The project override, the device's brand and manufacturer, the runtime probe |
| Editor | The editor setting, the project override, the selected runtime's `Vendor`, the runtime probe |
| Desktop game | `-noHMD` (none), `-XrPlugin=<Id>`, the project override, the selected runtime's `Vendor`, the runtime probe |
| Commandlet | Every vendor loads, so that everything cooks |
| Dedicated server | None |

- **Vendors are names, not an enum:** a vendor's `Id` in the vendor table (`Meta`, `Pico`), which `.uplugin` files and overrides use.
- **Don't add a later step that uses the HMD's device name.** It is known only after OpenXR creates its instance, too late for a vendor's extensions, and the probe has already seen anything it could find.
- **`GetXrPluginType()` detects the running vendor** from its marker module, so it is right whether the arbiter or the engine loaded the plugin. `GetArbitratedXrPluginType()` is the arbiter's own choice.

### The runtime probe

It covers what nothing else identifies: a runtime that names no vendor (SteamVR, whose system name for a Quest is `SteamVR/OpenXR : oculus`), no selected runtime, or an Android brand that matches no vendor.

- **It creates and destroys a bare OpenXR instance** before the engine creates its own. It runs once, and its answer is final.
- **No system name means no headset, so no vendor.** Oculus creates an instance without a headset but has no system; SteamVR refuses the instance.
- **Don't match on the vendor ID:** Meta's runtime reports a different one over Link.
- It starts SteamVR when no runtime is selected and SteamVR is the system's active runtime.

## Choosing the desktop runtime

`StartupModule` sets `XR_RUNTIME_JSON` before OpenXR creates its instance. This is for Windows only, and not for dedicated servers.

- **It selects the first runtime in `RuntimePriority` that is installed and running.** With none running, or under `-noHMD`, it selects none and the system's active runtime applies. A runtime that is only installed is never selected.
- **It ignores the vendor plugin override.** `FXrSelection::IsValid()` is the only link between runtime and plugin: it checks that they fit, and `SetupHmd()` logs a warning if they don't.
- **SteamVR comes first.** Meta's Link software usually runs from boot, so with Oculus first, SteamVR would rarely be chosen.
- **SteamVR counts as running only while `vrmonitor.exe` runs,** since `vrserver.exe` can outlive it.
- **The code runs before the engine is up,** so it uses no UObjects (runtime USTRUCTs as plain data) and reads options from the command line. It logs to `LogDrsXrRuntime`, which `Tools/CheckXrRuntime.ps1` looks for.

## Config

- **Both tables are in `Config/DefaultDrsXrPlatform.ini`,** the plugin's own config file. A project's file of the same name overrides it, and `!Runtimes=ClearArray` and the like replace a table.
- **Read them through `GConfig` and `FConfigText`.** They are needed at `EarliestPossible`, before reflection can import struct text. The settings classes only make the tables editable, and the `EditorExport` test checks that `FConfigText` reads what Project Settings writes.

## Checking the runtime selection

The `Drs.XrPlatform.Arbiter.*` tests cover the selection rule with fake inputs, and `Tools/CheckXrRuntime.ps1` the real locators and process checks. Build the Editor target, then run the script from the host project's root:

```
powershell -ExecutionPolicy Bypass -File Plugins/DrsXrFramework/Tools/CheckXrRuntime.ps1 -Expect SteamVR
```

| Case | Arguments |
|---|---|
| SteamVR open | `-Expect SteamVR` |
| SteamVR fully closed (`vrmonitor.exe` has exited), Link running | `-Expect Oculus` |
| Neither running | `-Expect None` |
| No HMD | `-Expect None -ExtraArgs '-noHMD'` |

No headset is needed. Without one OpenXR fails to start afterwards, which is expected.
