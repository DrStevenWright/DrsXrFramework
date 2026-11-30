# DrsInput

A wrapper around Enhanced Input: custom triggers and modifiers, input action and mapping context classes, helpers for adding and removing contexts, and the device-agnostic motion controller keys. `DrsInput` is the only module, and it has content (see below).

## What a project must set up

DrsInput only works fully when the host project's config uses its classes. These are project-facing contracts, so changing them is a host-project update:

- **`DefaultInputComponentClass=/Script/DrsInput.DrsEnhancedInputComponent` and `DefaultPlayerInputClass=/Script/DrsInput.DrsEnhancedPlayerInput`** in `DefaultInput.ini`. A pawn's input component is created from the first, and `UDrsMotionControllerInputComponent` can only bind to a `UDrsEnhancedInputComponent`. The second releases inputs that a context change interrupts. With the stock engine classes, the `Drs::Input` helpers silently skip the release, so no input is ever force-released.
- **`IMC_MotionController` in the Enhanced Input `DefaultMappingContexts`**, with `bAddImmediately=False`. OpenXR builds its actions and interaction profile suggestions from that list, so without the entry the runtime never sees the motion controller bindings. `ADrsPawn` (in `DrsCore`) adds the context to the player.

## Device-agnostic motion controller keys

`FMotionControllerHandKeys` (`DrsMotionControllerKeys.h`) defines one custom key per physical input, per hand, such as `Left_Trigger_Press`. The flow is: platform keys (for example Meta Touch) → `IMC_MotionController` → `UDrsInputAction`s → `UDrsMotionControllerInputComponent` → simulated device-agnostic keys → gameplay contexts, which only ever map to those keys.

- **The module registers the keys at startup,** from `StartupModule` (`Drs::Input::RegisterMotionControllerKeys`). It loads in the `PreDefault` phase so the keys exist before any asset that maps them loads. Don't move it to a later phase.
- **Key names are serialised into assets.** Every mapping context that maps one of these keys stores its `FName`. Renaming a key breaks those assets, so treat the names like a file format.
- **An action's `ActionID` must equal its key name.** The input component finds an action by ID, and the key it forwards has the same name. The actions and the global mapping context are in `Content/MotionController/`. Change a key name and its assets together.
- Platform-specific behaviour (controller capabilities, hand tracking, emulated inputs) doesn't belong here. A higher layer tells `UDrsMotionControllerInputComponent` about the controller through its setters. The exception is touch handling, which the component does itself (ported from CoreXr's motion controller input):
  - **Sensor modes.** A higher layer sets the touch sensors' modes for each new controller with `SetTriggerSensorMode`, `SetThumbSensorMode` and `SetButtonSensorMode` (the face buttons 1 and 2) (`EDrsMotionControllerSensorMode`), and tells the component about tracked hands with `SetTrackedHand`. DrsXrGame's XR manager does both, taking the modes from the motion controller config.
  - **Detect** trusts a sensor once it reports, **Supported** trusts it from the start, and **Unsupported** ignores it.
  - **Without a trusted sensor:**
    - moving the trigger, or moving or pressing the thumbstick, counts as touching it;
    - the trigger touch ends when the trigger returns to rest;
    - the thumb touch ends when a face button is touched or pressed, or the menu button is pressed. A press counts whatever the button sensor mode;
    - a face button counts as touched while it is pressed.
  - A trigger lift that arrives while the trigger is still pressed waits for the release.
  - A thumb sensor that still reports a touch while the thumb is on a button, with the thumbstick at rest for a second, is treated as stuck. The component then makes up thumbstick touches until the sensor reports again.
  - After a new controller, the fingers are taken to rest on the trigger and thumbstick sensors, so that the first real lift registers. No face button is taken to be touched.
  - The touch keys are only ever forwarded through this touch state. `IsTriggerTouched`, `IsThumbTouched`, `IsButton1Touched` and `IsButton2Touched` report it, and `Drs.Input.TouchSensors` tests it.

## Conventions

- **Layout:** `Public/DrsInput/` has the module-wide headers, with `MotionController/` for the motion controller area; its `.cpp` files mirror it in `Private/`. See "Source layout" in `Docs/CodingConventions.md`.
- **Triggers and modifiers live in `Private/`.** They are found through reflection, so they don't need exports.
- **Add and remove contexts through the `Drs::Input` helpers (`DrsInputUtils.h`),** not by calling Enhanced Input's local player subsystem directly. The helpers record the reasons each context was added for in the local player's `UDrsInputContextSubsystem` (so they are per player, and independent of any pawn or input component), and release inputs that the change would otherwise leave stuck.
- **Hands are `EDrsHand` and `EDrsHandMask`** from `DrsBase`, never `EControllerHand`.
