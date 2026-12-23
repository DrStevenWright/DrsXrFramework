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

## Choosing the desktop runtime

`Drs::XrRuntime::SelectRuntime` sets `XR_RUNTIME_JSON` before OpenXR creates its instance. This is for Windows only, and not for dedicated servers. It selects the first runtime in `RuntimePriority` that is installed and running, or none.

- **The code runs before the engine is up,** so it uses no UObjects (runtime USTRUCTs as plain data) and reads options from the command line.

## Config

- **Both tables are in `Config/DefaultDrsXrPlatform.ini`,** the plugin's own config file. A project's file of the same name overrides it, and `!Runtimes=ClearArray` and the like replace a table.
- **Read them through `GConfig` and `FConfigText`** (its header says why). The settings classes only make the tables editable, and the `EditorExport` test checks that `FConfigText` reads what Project Settings writes.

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
