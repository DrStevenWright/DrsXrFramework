# DrsInput

A wrapper around Enhanced Input: custom triggers and modifiers, input action and mapping context classes, helpers for adding and removing contexts, the device-agnostic motion controller keys and the tracked-hand gesture keys. One module, `DrsInput`, with content.

## What a project must set up

DrsInput works fully only when the host project's config uses its classes. These are project-facing contracts, so changing them is a host-project update:

- **`DefaultInputComponentClass=/Script/DrsInput.DrsEnhancedInputComponent` and `DefaultPlayerInputClass=/Script/DrsInput.DrsEnhancedPlayerInput`** in `DefaultInput.ini`. A pawn's input component is created from the first, and `UDrsMotionControllerInputComponent` binds only to a `UDrsEnhancedInputComponent`. The second releases inputs that a context change interrupts; with the stock class, the `Drs::Input` helpers silently skip the release.
- **`IMC_MotionController` in the Enhanced Input `DefaultMappingContexts`**, with `bAddImmediately=False`. OpenXR builds its actions and interaction profile suggestions from that list, so without it the runtime never sees the motion controller bindings. `ADrsPawn` (in `DrsCore`) adds the context to the player.

## Device-agnostic motion controller keys

`FMotionControllerHandKeys` (`DrsMotionControllerKeys.h`) defines one custom key per physical input per hand, such as `Left_Trigger_Press`. The flow: platform keys (e.g. Meta Touch) → `IMC_MotionController` → `UDrsInputAction`s → `UDrsMotionControllerInputComponent` → simulated device-agnostic keys → gameplay contexts, which map only to those keys.

- **The module registers the keys in `StartupModule`** (`Drs::Input::RegisterMotionControllerKeys`), at the `PreDefault` phase, so they exist before any asset that maps them loads. Don't move it later.
- **Key names are serialised into assets** (every mapping context that maps a key stores its `FName`). Treat them like a file format: renaming one breaks those assets.
- **An action's `ActionID` must equal its key name**, because the input component finds the action by ID and forwards the key of the same name. The actions and the global mapping context are in `Content/MotionController/`; change a key name and its assets together.
- Platform-specific behaviour (controller capabilities, hand tracking, emulated inputs) doesn't belong here: a higher layer tells `UDrsMotionControllerInputComponent` about the controller through its setters. The exception is touch handling, which the component does itself:
  - **Sensor modes.** For each new controller, a higher layer sets the touch sensors' modes (`EDrsMotionControllerSensorMode`) with `SetTriggerSensorMode`, `SetThumbSensorMode` and `SetButtonSensorMode` (face buttons 1 and 2), and reports tracked hands with `SetTrackedHand`. DrsXrGame's XR manager does both, from the motion controller config.
  - **Detect** trusts a sensor once it reports, **Supported** trusts it from the start, **Unsupported** ignores it.
  - **Without a trusted sensor:**
    - moving the trigger, or moving or pressing the thumbstick, counts as touching it;
    - the trigger touch ends when the trigger returns to rest;
    - the thumb touch ends when a face button is touched or pressed, or the menu button is pressed (a press counts whatever the button sensor mode);
    - a face button counts as touched while it is pressed.
  - A trigger lift that arrives while the trigger is still pressed waits for the release, through the axis updates as the trigger springs back (an axis update only makes up a missing touch, so it can't cancel the wait).
  - A trusted trigger sensor that misses a touch (the trigger moves with no touch on) is faulty: it stops being trusted until it reports again, with a warning the first time in a session. So the touch made up from the movement ends when the trigger returns to rest, since the sensor will send no lift for it. A touch it reports late, while the trigger is pressed, trusts it again and waits for its lift. A Supported sensor starts with the touch assumed on, so it can't be caught this way until it next reports.  - A thumb sensor still reporting a touch while the thumb is on a button, with the thumbstick at rest for a second, is treated as stuck: the component makes up thumbstick touches until the sensor reports again.
  - After a new controller, the fingers are taken to rest on the trigger and thumbstick sensors, so the first real lift registers. No face button is taken to be touched.
  - The touch keys are forwarded only through this touch state. `IsTriggerTouched`, `IsThumbTouched`, `IsButton1Touched` and `IsButton2Touched` report it; `Drs.Input.TouchSensors` tests it.
- **`GetGripAxis` and `GetTriggerAxis`** report the latest axis values (0 once released); `Drs.Input.AxisValues` tests them. `IsMenuPressed` reports the menu button, which has no touch sensor. DrsXrGame poses a controller hand from these and the touch state.

## Tracked-hand keys

`FTrackedHandKeys` (`TrackedHand/DrsTrackedHandKeys.h`) defines the tracked-hand gesture keys, in their own category ("DRS Tracked Hand"), such as `Left_Hand_Pinch_Axis`: an axis, a press and a ready key for pinch, aim activate and grasp, and one key per microgesture (swipes and thumb tap). DrsXrPlatform raises them from the OpenXR hand interaction profile; DRS's own gesture recognition will later raise the same keys, so mappings to them don't change.

- They are raw keys that gameplay contexts map directly, not part of the motion controller flow above, and have no input actions. Mapping them in `IMC_MotionController` onto the device-agnostic keys is left for later.
- Registered in `StartupModule` beside the motion controller keys, and their names are serialised into assets in the same way; `Drs.Input.TrackedHandKeys` tests them.

## Conventions

- **Layout:** module-wide headers in `Public/DrsInput/`, the motion controller area in `MotionController/` and the tracked-hand keys in `TrackedHand/`, mirrored in `Private/` (see "Files and folders" in `Docs/Conventions/UnrealCpp.md`).
- **Triggers and modifiers live in `Private/`.** Reflection finds them, so they need no exports.
- **Add and remove contexts through the `Drs::Input` helpers (`DrsInputUtils.h`),** never Enhanced Input's local player subsystem directly. The helpers record why each context was added in the local player's `UDrsInputContextSubsystem` (per player, independent of any pawn or input component), and release inputs the change would otherwise leave stuck.
