# Project settings

The engine settings a host project needs for XR rendering and Android/Quest packaging. [DrsXrTestProject](https://github.com/DrStevenWright/DrsXrTestProject)'s `Config/DefaultEngine.ini` and `Config/Android/AndroidEngine.ini` set all of them, with a comment for each group, and are the reference to copy from. Game mode, game instance and input config are in the plugins' own docs (see "Add it to your own project" in the [README](../README.md)).

## Required

The framework is built and tested only with these, and some features depend on them.

- **Forward shading with MSAA** (`r.ForwardShading=True`, `r.AntiAliasingMethod=3` with `r.MSAACount=4`, and `r.Mobile.AntiAliasing=3`). DrsXrGame's hand materials are set up for them, not for TAA (see `GameSupport/DrsXrGame/CLAUDE.md`).
- **Instanced stereo and mobile multi-view** (`vr.InstancedStereo=True`, `vr.MobileMultiView=True`). The view fade in DrsGraphicsUtils handles multi-view.
- **Passthrough** needs `r.Mobile.PropagateAlpha=1` in `DefaultEngine.ini` (`[/Script/Engine.RendererSettings]`, where UBT reads it when packaging; it must be `1`, not `True`, which UBT writes to the Android manifest as `0`, and Project Settings writes `True` back if Mobile Alpha Output is changed there) and `xr.OpenXRInvertAlpha=True`; without both it is reported as unsupported (see `Platform/DrsXrPlatform/CLAUDE.md`). A project that doesn't use it can turn off Enable Passthrough (Project Settings > DRS > XR Platform), which also leaves it out of the Android manifest.
- **Android packaging for Quest:** Package for Meta Quest (`bPackageForMetaQuest=True`), since DrsXrPlatform's manifest entries for Quest depend on it, and Package for OpenXR Immersive, which its entries for PICO depend on, arm64 only, Vulkan only (no ES 3.1), and minimum and target SDK 32.

## Recommended defaults

Choices for frame rate on standalone headsets, which a project may change:

- Mobile hardware class with scalable graphics.
- No Lumen (`r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`), no virtual shadow maps (`r.Shadow.Virtual.Enable=0`) and no Nanite; static lighting allowed.
- Auto exposure, ambient occlusion, motion blur, bloom and lens flare off by default.
- No hardware occlusion queries (`r.AllowOcclusionQueries=False`); a software occlusion feature will replace them.
- Hands start opaque on standalone headsets: `Drs.XrGame.HandTranslucencyMode=OpaqueByDefault` in the `Android` device profile (`DefaultDeviceProfiles.ini`), since translucent hands cost an extra custom depth pass. Elsewhere they start translucent (see `GameSupport/DrsXrGame/CLAUDE.md`).
- Fewer shader permutations (`r.DiscardUnusedQuality=True`), and PSO precaching and fixed foveated rendering on Android.
