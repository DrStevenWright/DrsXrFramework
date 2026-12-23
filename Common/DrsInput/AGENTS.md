# DrsInput

A wrapper around Enhanced Input: custom triggers and modifiers, input action and mapping context classes, the device-agnostic motion controller keys and the tracked-hand gesture keys.

- **The input classes and `IMC_MotionController` are project-facing contracts:** a host project's config names them (see "Game classes and input" in [`Docs/ProjectSettings.md`](../../Docs/ProjectSettings.md)), so changing them is a host-project update.
- **Add and remove contexts through the `Drs::Input` helpers (`DrsInputUtils.h`),** never Enhanced Input's local player subsystem directly. The helpers record why each context was added, and release inputs that the change would otherwise leave stuck.
- **Triggers and modifiers live in `Private/`.** Reflection finds them, so they need no exports.

## Keys

- **Register keys in `StartupModule`,** at the `PreDefault` phase, so that they exist before any asset that maps them loads. Don't move it later.
- **Key names are serialised into assets.** Treat them like a file format: renaming one breaks every mapping context that maps it.

## Motion controller keys

`FMotionControllerHandKeys` has one key per physical input per hand, such as `Left_Trigger_Press`. Platform keys go through `IMC_MotionController` and its `UDrsInputAction`s to `UDrsMotionControllerInputComponent`, which simulates the device-agnostic keys.

- **Map gameplay contexts only to the device-agnostic keys,** never to a platform's.
- **An action's `ActionID` must equal its key name:** the input component finds the action by ID and forwards the key of the same name. The actions are in `Content/MotionController/`; change a key name and its assets together.
- **Platform-specific behaviour doesn't belong here.** A higher layer tells `UDrsMotionControllerInputComponent` about the controller through its setters, as DrsXrGame's XR manager does for the sensor modes and tracked hands.

### Touch sensors

The component does its own touch handling, because sensors can be missing, faulty or stuck. `Drs.Input.TouchSensors` tests it.

- **Forward the touch keys only through this touch state,** never straight from a sensor.
- **A sensor is trusted** once it reports ('Detect'), from the start ('Supported') or never ('Unsupported'). Without a trusted one, touches are made up from presses and movement.
- **A trigger lift that arrives while the trigger is still pressed waits for the release.** An axis update may only make up a missing touch, so that it can't cancel the wait.
- **A trusted trigger sensor that misses a touch stops being trusted** until it reports again. A 'Supported' one can't be caught this way until it next reports, since its touch is assumed at first.
- **A thumb sensor that still reports a touch while the thumb is on a button,** with the thumbstick at rest for a second, is treated as stuck.
- **After a new controller, the fingers are taken to rest on the trigger and thumbstick,** so that the first real lift registers.

## Tracked-hand keys

`FTrackedHandKeys` has the tracked-hand gesture keys, such as `Left_Hand_Pinch_Axis`. DrsXrPlatform raises them from the OpenXR hand interaction profile; DRS's own gesture recognition will later raise the same keys, so mappings to them won't change.

- **Gameplay contexts map them directly.** They aren't part of the motion controller flow and have no input actions.
