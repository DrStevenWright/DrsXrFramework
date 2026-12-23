# DrsInput

A wrapper around Enhanced Input: custom triggers and modifiers, input action and mapping context classes, the device-agnostic motion controller keys and the tracked-hand gesture keys.

- **The input classes and `IMC_MotionController` are project-facing contracts:** a host project's config names them (see "Game classes and input" in [`Docs/ProjectSettings.md`](../../Docs/ProjectSettings.md)), so changing them is a host-project update.
- **Add and remove contexts through the `Drs::Input` helpers (`DrsInputUtils.h`),** never Enhanced Input's local player subsystem directly. The helpers record why each context was added, and release inputs that the change would otherwise leave stuck.
- **Keep the `DrsInput` module at `PreDefault`** (in `DrsInput.uplugin`), so that its keys exist before any asset that maps them loads.
- **Triggers and modifiers live in `Private/`.** Reflection finds them, so they need no exports.

## Motion controller keys

`FMotionControllerHandKeys` has one key per physical input per hand, such as `Left_Trigger_Press`. Platform keys go through `IMC_MotionController` and its `UDrsInputAction`s to `UDrsMotionControllerInputComponent`, which simulates the device-agnostic keys.

- **Map gameplay contexts only to the device-agnostic keys,** never to a platform's.
- **A motion controller action's `ActionID` must equal its key name.** The actions are in `Content/MotionController/`; change a key name and its assets together.
- **The component does its own touch handling,** because sensors can be missing, faulty or stuck. `Drs.Input.TouchSensors` tests it.

## Tracked-hand keys

`FTrackedHandKeys` has the tracked-hand gesture keys, such as `Left_Hand_Pinch_Axis`. DrsXrPlatform raises them from the OpenXR hand interaction profile; DRS's own gesture recognition will later raise the same keys, so mappings to them won't change.

- **Gameplay contexts map them directly.** They aren't part of the motion controller flow and have no input actions.
