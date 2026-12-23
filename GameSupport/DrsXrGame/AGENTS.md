# DrsXrGame

Shared XR gameplay pieces: the XR manager, the motion controllers, the hands, their aim poses and laser pointers, and the config lookups for each device's controllers and tracked hands.

## Rules

- **Get other XR components through the XR manager.** Find it once with `UDrsXrManagerComponent::FindXrManager` (the one on the component's owner), keep a weak pointer, and ask it for the components you need. Don't search attachments or the owner for them.
- **The manager drives only the local user's pawn,** and only it sets a hand's controller mode (`SetControllerMode` takes its `TBadge`).
- **Set a component's `Hand` during setup,** in the details panel or with `SetHand`. It is fixed once play begins.
- **Hide, recolour or move a hand through its votes** (`HideHand`, `SetHandColour`, `SetHandTranslucent`, `RequestControlOfHandTransform`), each with its own reason (an `FName`), since several systems can act on a hand at once. Don't set that state directly.
- **Set assets where a component is used,** normally on `BP_DrsPawn` (in DrsCore), not in C++. A Blueprint holds hard references, so a cook includes them.
- **To get the other hand, mirror the data,** with `Drs::XrGame::MirrorHandRelative*`. Never give a hand mesh a negative scale: it breaks physics bodies, flips the axes of everything attached, and complicates writing tracked joints.
- **Work out a tracked hand's pose in the hand mesh, on the game thread.** Only the anim instance can write bones, so its `Evaluate` writes the pose on a worker thread, but it never reads engine XR state. The hand's own state stays on the hand mesh.

## Reference

| Read | Before changing |
|---|---|
| [`XrManager.md`](../../AgentDocs/DrsXrGame/XrManager.md) | `UDrsXrManagerComponent`, `IDrsXrComponentsInterface`, `UDrsXrMotionControllerComponent`, or how hand calls replicate |
| [`Hands.md`](../../AgentDocs/DrsXrGame/Hands.md) | `UDrsHandMeshComponent`, `UDrsCullingMeshComponent`, the hand meshes, materials, sockets or collision, or hand translucency |
| [`HandPosing.md`](../../AgentDocs/DrsXrGame/HandPosing.md) | `UDrsHandAnimInstance`, `DrsTrackedHandPose.h`, or the `ABP_Hand_*` or `AS_HandPose_*` assets |

## Aims and the laser pointer

- **Aims aren't replicated:** a remote pawn computes the same ray from the replicated head and hand transforms. So keep the estimate in `UDrsBodyComponent` stateless (`HeadYawWithDeadZone` is the exception, kept for comparison).
- **A pawn has one `UDrsBodyComponent`,** so that all its aims agree; without one an aim doesn't aim. Attach it to the tracking origin, never the camera, whose pitch and roll it must not take.
- **An aim (`UDrsAimPoseComponent`) doesn't know what it is used for.** Put behaviour in its `UDrsAimPoseConfig` asset, which aims for the same purpose share: `DA_PointerAimConfig` and `DA_TeleportAimConfig` in `/DrsXrGame/Configuration`.
- **Keep the tick order** hand mesh, body, aim, laser, so that each follows the same frame's pose.
- **Show the laser (`UDrsLaserPointerComponent`) through its votes** (`SetLaserShown`, `SetLaserHidden`): it is off with none. It ignores its parents' visibility and fades with its hand's mesh instead.
- The laser must draw after the translucent hands (`TranslucentSortPriority` 1). Its look, including a constant width on screen, is in its material (`/DrsXrGame/Laser/M_LaserPointer`).

## Joints and config lookups

- **A new hand mesh needs its own `UDrsHandJointLookup`,** which maps each `EDrsHandJoint` to a bone or socket. Set `Mesh` on the asset, so that data validation checks the names. A joint the mesh lacks falls back to its parent.
- **In the controller and tracked-hand config lookups, the first matching entry wins,** so an entry with an empty key goes last, as the default. A key field that is set never matches an unknown value.
- **Author a motion controller entry for both hands as the left hand;** it is mirrored for the right. An entry for one hand is mirrored for the other only when nothing else matches, the default included, so to share it ahead of the default, make it for both hands.
- **Runtime names in a key** are the arbiter's (`UDrsXrArbiterSettings::Runtimes`), plus `Android` for standalone devices.
- The framework's lookups are `DA_MotionControllerConfig` and `DA_TrackedHandConfig`, in `/DrsXrGame/Configuration`. The offsets for the PICO controllers still need checking on a device.

## Console variables and settings

- **Declare every console variable in `DrsXrGameDebug.h`,** named `Drs.XrGame.<Name>`, with the DrsBase wrappers (`Drs::TConsoleVar`, `Drs::FHandConsoleVar`), which are cheap to read every frame.
- **Add to `UDrsXrGameSettings` only what several components share;** a per-component choice is a property. Its defaults are in `Config/DefaultDrsXrGame.ini`, which a project's file of the same name overrides.
- **A soft reference in the settings isn't cooked by itself.** A project that ships the hand collision view must cook `HandCollisionRenderMaterial`, for example through Directories to Always Cook.

## Tests

- `DrsXrGameTests` needs no headset, and builds its hands in code rather than loading content. Data validation checks the assets instead.
- **Don't name a test after another test plus a dot** (`HandPose.Mirror` beside `HandPose`): the runner then treats the first as a group and drops it.
