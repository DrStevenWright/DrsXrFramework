# Cross-platform XR

As a cutting-edge technology, XR is always in a state of flux. As a consequence, support for XR devices in engines such as Unreal has also been in various states of flux. The following document discusses aspects of the cross-platform XR support in the DRS framework, and the design decisions behind them.

## Contents

- [A Warning From History](#a-warning-from-history)
- [DRS Motion Keys](#drs-motion-keys)
- [DRS Aim Poses](#drs-aim-poses)
- [DRS Hand Placement](#drs-hand-placement)
- [DRS Controller Capabilities](#drs-controller-capabilities)
- [DRS Project Settings and Manifest](#drs-project-settings-and-manifest)
- [DRS XR Runtime Arbitration](#drs-xr-runtime-arbitration)
- [DRS XR Plugin Arbitration](#drs-xr-plugin-arbitration)

## A Warning From History

The goal of a cross-platform XR application is to have a single build that works on all the supported devices. There should be no need for separate build pipelines and distribution mechanisms aside from the usual build targets: Desktop (Windows), Standalone (Android), Server (Windows/Linux). This worthy goal, however, has been historically frustrated by a myriad of factors, including but not limited to:

- Many different controller layouts and capabilities. 
- Different tracking behaviour per controller type, requiring custom hand mesh and laser pointer placement for each one.
- Some headsets reported when they were worn/removed and some didn't.
- Some platforms did not let you return to your application after opening the system menu (e.g. to adjust the guardian)!
- Wildly variable performance.
- Countless QA bugs complaining about quirks of the device OS that developers have zero control over.

Developing a feature set that worked seamlessly and intuitively across such a fragmented landscape was a constant battle. Way back in the depressingly distant past, Unreal Engine supplied custom plugins for each supported VR platform. There were plugins for Oculus, SteamVR and Windows Mixed Reality. Additionally, a wide range of input keys were provided to cover various different motion controller devices (Vive, Valve Index, etc.)

The advantage was that these plugins were maintained by Epic and therefore generally stable and, more importantly, _coexistent_. The disadvantage was that adding support for a new device required either waiting for a future engine version to add it, or relying on SteamVR's multiplatform support. For enterprise customers, however, a gaming platform like Steam was not a welcome prerequisite.

Then along came OpenXR...

OpenXR was (and is) an attempt to standardise support for existing and future XR devices. The idea was that any device with a compliant OpenXR runtime could be supported by any OpenXR-compliant application without needing device-specific code. An existing application could automatically work with new devices by emulating their controllers against some known profile. In theory, this would give out-of-the-box cross-platform support, a level of futureproofing, and no explicit reliance on Steam.

From UE 4.27, OpenXR became a viable solution for cross-platform support. From 5.0 it became the recommended standard, and across 5.1-5.3 the old VR plugins were ultimately removed. However, the early days of OpenXR adoption were not without problems, to put it mildly...

The early OpenXR standard covered only a minimal 'lowest common denominator' feature set. As a result, performance was generally reduced compared to running with the dedicated plugins. Additionally, some important features (such as knowing when the headset was worn or not) were lost. The OpenXR 'grip' and 'aim' poses did not solve the problem of placing hand meshes and laser pointers. These still needed to be custom-configured per device. Worse still, a single controller sometimes needed different configurations depending on which OpenXR runtime was being used. Despite all of the attractive promises of OpenXR, it was also still sometimes necessary to create custom plugins to add the motion controller keys needed by new devices.

It was a time of very creative workarounds and a general feeling of having taken a massive step backwards. And it was about to get worse...

Getting the best feature set and performance for a device required vendor-specific XR plugins (such as MetaXR, ViveOpenXR, PICOOpenXR) and, optionally, a custom fork of the Unreal Engine itself. Some devices may not work at all without the above. Effectively, this brought us back to the original setup of having a dedicated plugin per platform. The important difference, however, is that these plugins were not maintained by Epic. As a result, their stability and feature sets were highly variable and, most critically, the plugins _did not_ coexist!

With a great deal of creative hackery, it was possible to make a system that automatically arbitrated the MetaXR, ViveOpenXR and PICOOpenXR plugins. With that, it was possible to create a single standalone Android build that worked on all three platforms. To keep a single build, it was (and still is) necessary to avoid vendor-specific forks of Unreal Engine, and so forgo their shiny offerings. Also, the aforementioned hackery made updating the plugins a much more fraught affair.

If all this wasn't unpleasant enough, Meta hid many of their best features and optimisations behind a custom _'OVR'_ API. As a result, a cross-platform application required a fair amount of bespoke code targeting the different APIs. By this point, the cross-platform dance had become more of a violent moshpit!

Over time, however, there have been significant changes both in Unreal Engine's OpenXR integration and in the vendor-specific XR plugins targeting the new engine versions. Most of the features and optimisations that relied upon those plugins can now be achieved via Unreal's own API. Meta's annoying OVR API has been deprecated. (Good riddance!) MetaXR and PICOOpenXR are no longer strictly needed except for a gradually dwindling set of niche features. We see a clear shift away from vendor-specific XR plugins and back towards the dream of a single build working on all devices. There's still a way to go yet, but we are perhaps starting to win the battle...

So what is the lesson from all this? The key takeaway is TRUST NO-ONE! If something claims to be OpenXR-compliant, if it claims to have out-of-the-box cross-platform support, do not believe it. Do not assume that everything will work seamlessly together across all modes without the need for various degrees of tweaking or customisation. If the DRS framework at times seems overly complex, offering options that you do not see a need for, then be assured that those features were born in pain, and are kept out of an abundance of caution.

## DRS Motion Keys

Different motion controller types come and go. Although OpenXR allows an unknown controller to be emulated via similar known controllers, it will still be necessary sometimes to add input bindings for a new motion controller profile (or remove the bindings belonging to a deprecated controller). Finding and maintaining all of the input mapping contexts across a whole project (or multiple projects) is simply not a good workflow.

DRS removes this headache for you. A single input mapping context (IMC_MotionController) binds all the different device-specific motion controller keys, and forwards them to DRS's own set of device-agnostic motion controller keys. These keys are located in the _DRS Motion Controller_ category. By using these keys rather than the per-controller ones, adding/removing controllers is then simply a matter of updating IMC_MotionController. It also opens up the option of simulating motion controller inputs with a keyboard, mouse and/or gamepad.

<p align="center">
  <img src="Images/DeviceIndependentMotionKeys.png" title="Using device-agnostic motion keys in input mappings.">
</p>

## DRS Aim Poses

In theory, OpenXR allows runtimes to supply an appropriate pointer transform for the current controller. This is identified by the _Aim Pose_ motion source. _In theory_, this gives you exactly the same pointer behaviour that the device's OS uses for its own pointers. Experience, however, paints quite a different picture.

Aiming is a fundamental part of the user experience and of the sense of immersion, so DRS does not leave it at the mercy of the various OpenXR runtimes and their extensions. Instead, it offers an entirely procedural aiming system. This system (via `DrsBodyComponent` and `DrsAimPoseComponent`) uses an estimate of the user's body direction and shoulder positions to generate pointing behaviour that behaves consistently and predictably across all devices, runtimes and tracking modes.

There are several additional advantages to this system:
- DRS aim behaviour is highly tunable via the `DrsAimPoseConfig` assets.
- DRS aim behaviour is not limited to a single pose per controller. For example, it is possible to have separate instances for laser pointers and for teleport beams, each with their own behaviour.
- DRS supports custom, smoothed aiming behaviour for tracked hands.

<p align="center">
  <img src="Images/AimPoseConfig.png" width="500" title="Aim settings in a DrsAimPoseConfig asset.">
</p>

## DRS Hand Placement

An extremely important part of VR (and XR experiences in general) is that the virtual hands should feel like an accurate reflection or extension of your real hands. Hand-tracking mode gets this essentially for free. Physical motion controllers are, however, another matter. In this case, the system tracks the controller rather than the hand. Where your virtual hand should be drawn largely depends on where your real hand is placed relative to the controller. Largely, but not _entirely_...

Depending on how your hand is _posed_ relative to the controller, matching the virtual hand to it can result in something that feels unnatural. (This is most noticeable on some of the larger motion controllers of the past.) There is always a certain amount of subjectivity involved in getting something that _feels_ right.

With OpenXR 1.1, the _Grip-Surface_ pose (sometimes called the _Palm Pose_) is available as standard. DRS uses this to derive a hand placement that feels natural without any additional configuration. That being said, from bitter experience, DRS does not assume that all permutations of controllers and runtimes will produce results of similar accuracy. For this reason, the `MotionControllerConfigLookup` is provided, which allows the hand mesh placement to be tweaked per device, controller profile (real or emulated) and/or runtime. The hope is, of course, that this should become unnecessary as OpenXR runtimes start supporting the grip surface pose in a more consistent way.

<p align="center">
  <img src="Images/MotionControllerConfigLookup.png" title="Configuring motion controller properties for different combinations of device, controller profile, and OpenXR runtime.">
</p>

## DRS Controller Capabilities

Fortunately, motion controllers these days are settling down to a consistent layout. Also, Unreal Engine's Enhanced Input system provides a welcome layer of abstraction from device-specific quirks. Code no longer needs to check whether the current controller has a thumbstick, for example. One area, however, where the motion controller capabilities can still vary is the touch sensors. For example, at the time of writing, a PICO 4 Ultra controller may or may not have touch sensor capabilities depending on which runtime you are using!

The DRS framework's `MotionControllerConfigLookup` also allows touch sensor capabilities to be declared for specific controller/runtime permutations. By default, it will assume the sensors do not exist until such a time that an input is detected from one.

Another problem with touch sensors concerns their general reliability. They are prone to breaking down, and can become unreliable as the sensor surface accumulates dirt and grease from your skin. DRS takes special care not to assume that a touch sensor, once detected, will always work as expected. Special fault detection and handling prevents the input system from getting stuck in a bad state.

Given the flakiness of touch sensors and the inconsistency of their support, it is recommended to use them for cosmetic purposes only (e.g. hand animation). If you must use them for functional purposes, make sure the same actions can be performed by other means.

## DRS Project Settings and Manifest

In the realm of cross-platform XR, there has been a definite shift away from vendor-specific plugins such as MetaXR and PICOOpenXR. For this reason, and also for reasons of licensing and redistribution rights, the DRS framework takes the decision to be completely independent of such plugins. All features and optimisations are implemented as much as possible via Unreal Engine's platform-agnostic OpenXR API.

However, not all XR behaviours can be configured at runtime via OpenXR. For standalone Android builds, certain settings need to be baked into the application during packaging. This is done by means of an XML _manifest_ file (`AndroidManifest.xml`), which plugins modify during packaging using scripts written in the Unreal Plugin Language (UPL). The contents of the manifest include enabling permissions for device features like passthrough and hand-tracking. The manifest entries are typically vendor-specific, written by the corresponding vendor plugins from their own project settings.

DRS instead adds its own platform-agnostic settings (under Project Settings > DRS > XR Platform). During packaging, DRS's own manifest script (`DrsXrPlatform_UPL.xml`) applies these settings for each supported vendor. (Note: the settings are saved in `DefaultEngine.ini` rather than in a plugin config file, because UPL scripts can only read the engine's standard config files.)

The manifest script runs only for the platform(s) being packaged. To this end, a project must have one or more of the following Android packaging options enabled:
- Package for Meta Quest
- Package for OpenXR Immersive (e.g. for PICO devices)

Despite the shift away from vendor plugins, they are far from redundant. Some more advanced or device-specific features may still require such plugins. At the time of writing (for UE 5.8), this includes things like body-tracking, spatial anchors and scene understanding. Although the DRS framework does not depend on such plugins, it is an important requirement that it should seamlessly coexist with them in any project that chooses to add them.

This comes with one important caveat. UPL scripts are run in an order that the DRS framework does not control. Where multiple scripts are writing to the same settings, the DRS version will typically win. More critically, however, where multiple scripts are writing the same _meta-data_, this will fail the build. A vendor plugin's script may therefore need to be patched to remove the conflict.

## DRS XR Runtime Arbitration

All OpenXR-based applications depend upon an OpenXR _runtime_, one that supports the target hardware. When launching the application, its OpenXR loader needs to know which runtime to use and where to find it. For standalone sessions that runtime is located on the headset itself. For tethered sessions (sometimes known as PCVR), the runtime is installed somewhere on your computer.

These runtimes are installed automatically alongside the streaming software for your device (Meta Link, SteamVR, PICO Connect, Viveport, and so on). When Windows Mixed Reality was still a thing, its runtime shipped with Windows itself. The point is, one typically doesn't need to be concerned with where the runtime comes from, only which runtime will be used.

Telling OpenXR which runtime to use is something that is typically done outside of the application. At its easiest, it is simply a matter of configuring the settings of the streaming software. At its worst, it can involve locating it yourself and then messing around with environment variables or registry entries. Either way, this can be a total headache if you are a developer or QA tester who needs to frequently switch between different devices and/or streaming clients.

The DRS framework removes this headache for you. Upon launch, it identifies the required runtime based upon which streaming services are currently running on the computer. It then configures an environment variable in time for the OpenXR loader to read it and use it. You don't need to mess with settings, variables or registry at all.

This process is entirely data-driven, being based upon a set of rules in the `XR Arbiter` project settings. These rules name a runtime type, the processes that identify it and the location of the required runtime. You can add or remove rules as you see fit. You can also tune their priority order in the arbitration process so that, for example, multiplatform runtimes like SteamVR come first (without this, SteamVR would _never_ be selected for some headsets).

<p align="center">
  <img src="Images/OpenXRRuntimeArbitrationSettings.png" title="Project settings defining OpenXR runtime arbitration rules.">
</p>

## DRS XR Plugin Arbitration

As stated earlier, although the DRS framework does not depend on vendor XR plugins (such as MetaXR and PICOOpenXR), it strives to coexist in any project that chooses to add them. Mostly, this is simply a matter of disabling any vendor project settings that conflict with their DRS equivalents, and patching the Android manifest scripts as explained [here](#drs-project-settings-and-manifest).

The real problem arises for projects that wish to enable vendor-specific plugins while retaining cross-platform support (or, worse still, enable plugins from multiple vendors). XR plugins from different vendors are _not_ designed to coexist with each other. Although the nature of that incompatibility has reduced in recent years and with more recent engine versions, running multiple XR plugins at the same time is still undefined behaviour.

There is no neat, guaranteed solution for this. That being said, the DRS framework does offer some arbitration tools to help address the problem. The core concept is that an XR plugin's modules will be prevented from initialising until the system has decided which plugin is required for the current session.

In order to integrate a vendor plugin with this arbitration process, it is necessary to modify that plugin. As shown below, the first step is to add an `ArbitratedXrPlugin` field to the `.uplugin` file, in order to identify a specific vendor. Then, for each module, the `LoadingPhase` field must be set to `None`, while a new `ArbitratedLoadingPhase` field must be added to point to the previous loading phase. (Note: It is possible to bind multiple plugins from the same vendor to a shared `ArbitratedXrPlugin` identifier.) Obviously, all such plugin modifications will need to be maintained whenever you update the engine version. Pay particular attention to any modules that are added, removed or have their loading phase changed.

<p align="center">
  <img src="Images/ConfiguringPluginDescriptorForArbitration.png" title="Configuring a plugin descriptor for arbitration.">
</p>

As with [DRS XR Runtime Arbitration](#drs-xr-runtime-arbitration), this process is entirely data-driven. The `XR Arbiter` project settings define a set of rules that inform the arbiter which plugin to select, by comparing certain identifying keywords against properties of the hardware and/or runtime.

<p align="center">
  <img src="Images/OpenXRPluginArbitrationSettings.png" title="Project settings defining XR plugin arbitration rules.">
</p>

One drawback of this system is that the editor will not load the plugin's project settings unless a device of an appropriate type is connected. You can, if necessary, force the editor to choose a particular plugin type via the **Editor Override** setting (under Editor Preferences > DRS > XR Arbiter > XR Vendor Plugin). This will require an editor restart. Also, remember to reset this setting when you are finished with it.

<p align="center">
  <img src="Images/ConfiguringEditorForXrPlugin.png" width="427" title="Forcing the editor to use a particular XR plugin.">
</p>

The above arbitration process solves the bulk of the compatibility issues you will encounter, but there will always be special cases which are beyond the scope of the DRS framework to handle. One specific special case that needs to be mentioned concerns the registration of shader directories. Where a vendor plugin registers its own shaders source directory, this code _must_ be run, regardless of whether the owning plugin is selected by the arbiter. The application will crash if the code isn't called. The solution is to move the shader code into its own module that is exempt from arbitration, such as the OculusXRShaders module shown below.

<p align="center">
  <img src="Images/ExcludingModuleFromPluginArbitration.png" title="Configuring a plugin descriptor to exclude specific modules from arbitration.">
</p>
