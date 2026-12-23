# Project settings

The engine settings a host project needs for the framework's game classes and input, XR rendering and Android/Quest packaging. The DRS host projects ([DrsXrProject](https://github.com/DrStevenWright/DrsXrProject) and [DrsXrTestProject](https://github.com/DrStevenWright/DrsXrTestProject)) already set all of them, in `Config/DefaultEngine.ini`, `Config/DefaultInput.ini` and `Config/Android/AndroidEngine.ini`.

## Game classes and input

Enable the `DrsCore` plugin in the `.uproject`; it enables the rest of the framework. Then set:

- **Game mode and game instance,** in `DefaultEngine.ini`:

  ```ini
  [/Script/EngineSettings.GameMapsSettings]
  GlobalDefaultGameMode=/DrsCore/BP_DrsGameMode.BP_DrsGameMode_C
  GameInstanceClass=/DrsCore/BP_DrsGameInstance.BP_DrsGameInstance_C
  ```

- **Input classes,** in `DefaultInput.ini`:

  ```ini
  [/Script/Engine.InputSettings]
  DefaultPlayerInputClass=/Script/DrsInput.DrsEnhancedPlayerInput
  DefaultInputComponentClass=/Script/DrsInput.DrsEnhancedInputComponent
  ```

  A pawn's input component is created from `DefaultInputComponentClass`, and `UDrsMotionControllerInputComponent` binds only to a `UDrsEnhancedInputComponent`. `DefaultPlayerInputClass` releases inputs that a context change interrupts; with the stock class, the `Drs::Input` helpers silently skip the release.
- **The motion controller mapping context,** also in `DefaultInput.ini`:

  ```ini
  [/Script/EnhancedInput.EnhancedInputDeveloperSettings]
  +DefaultMappingContexts=(InputMappingContext="/DrsInput/MotionController/IMC_MotionController.IMC_MotionController",Priority=0,bAddImmediately=False,bRegisterWithUserSettings=False)
  ```

  OpenXR builds its actions and interaction profile suggestions from this list, so without it the runtime never sees the motion controller bindings. Keep `bAddImmediately=False`: `ADrsPawn` adds the context to the player.

## Required rendering and packaging settings

The framework is built and tested only with these, and some features depend on them.

- **Forward shading with MSAA** (`r.ForwardShading=True`, `r.AntiAliasingMethod=3` with `r.MSAACount=4`, and `r.Mobile.AntiAliasing=3`). DrsXrGame's hand materials are set up for them, not for TAA.
- **Instanced stereo and mobile multi-view** (`vr.InstancedStereo=True`, `vr.MobileMultiView=True`). The view fade in DrsGraphicsUtils handles multi-view.
- **Passthrough** needs `r.Mobile.PropagateAlpha=1` in `DefaultEngine.ini` (`[/Script/Engine.RendererSettings]`, where UBT reads it when packaging; it must be `1`, not `True`, which UBT writes to the Android manifest as `0`, and Project Settings writes `True` back if Mobile Alpha Output is changed there) and `xr.OpenXRInvertAlpha=True`; without both it is reported as unsupported. A project that doesn't use it can turn off Enable Passthrough (Project Settings > DRS > XR Platform), which also leaves it out of the Android manifest.
- **Android packaging for Quest:** Package for Meta Quest (`bPackageForMetaQuest=True`), since DrsXrPlatform's manifest entries for Quest depend on it, and Package for OpenXR Immersive, which its entries for PICO depend on, arm64 only, Vulkan only (no ES 3.1), and minimum and target SDK 32.

## Recommended defaults

Choices for frame rate on standalone headsets, which a project may change:

- Mobile hardware class with scalable graphics.
- No Lumen (`r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`), no virtual shadow maps (`r.Shadow.Virtual.Enable=0`) and no Nanite; static lighting allowed.
- Auto exposure, ambient occlusion, motion blur, bloom and lens flare off by default.
- No hardware occlusion queries (`r.AllowOcclusionQueries=False`); a software occlusion feature will replace them.
- Hands start opaque on standalone headsets: `Drs.XrGame.HandTranslucencyMode=OpaqueByDefault` in the `Android` device profile (`DefaultDeviceProfiles.ini`), since translucent hands cost an extra custom depth pass. Elsewhere they start translucent.
- Fewer shader permutations (`r.DiscardUnusedQuality=True`), and PSO precaching and fixed foveated rendering on Android.
