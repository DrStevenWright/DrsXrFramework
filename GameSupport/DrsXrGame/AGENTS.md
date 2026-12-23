# DrsXrGame

Shared XR gameplay pieces: the XR manager, the motion controllers, the hands, their aim poses and laser pointers, and the config lookups that say how each device's controllers and tracked hands are handled. It depends publicly on `DrsXrPlatform` (controller type and mode, motion sources, the arbiter's runtime names) and `DrsInput` (the motion controller sensor modes), because its public headers use their types.

## Rules

- **Get other XR components through the XR manager.** Find it once with `UDrsXrManagerComponent::FindXrManager` (the one on the component's owner), keep a weak pointer, and ask it for the components you need. Don't search attachments or the owner for them.
- **The manager drives only the local user's pawn,** and only it sets a hand's controller mode (`SetControllerMode` takes its `TBadge`).
- **Set a component's `Hand` during setup,** in the details panel or with `SetHand`. It is fixed once play begins.
- **Hide, recolour or move a hand through its votes** (`HideHand`, `SetHandColour`, `SetHandTranslucent`, `RequestControlOfHandTransform`), each with its own reason (an `FName`), since several systems can act on a hand at once. Don't set that state directly.
- **Set a hand's assets on `BP_DrsPawn`** (in DrsCore), not in C++. A Blueprint holds hard references, so a cook includes them.
- **To get the other hand, mirror the data,** with `Drs::XrGame::MirrorHandRelative*`. Never give a hand mesh a negative scale: it breaks physics bodies, flips the axes of everything attached, and complicates writing tracked joints.
- **Work out a tracked hand's pose in the hand mesh, on the game thread.** Only the anim instance can write bones, so its `Evaluate` writes the pose on a worker thread, but it never reads engine XR state. The hand's own state stays on the hand mesh.

## Reference

| Read | Before changing |
|---|---|
| [`XrManager.md`](../../AgentDocs/DrsXrGame/XrManager.md) | `UDrsXrManagerComponent`, `IDrsXrComponentsInterface`, `UDrsXrMotionControllerComponent`, or how hand calls replicate |
| [`Hands.md`](../../AgentDocs/DrsXrGame/Hands.md) | `UDrsHandMeshComponent`, `UDrsCullingMeshComponent`, the hand meshes, materials, sockets or collision, or hand translucency |
| [`HandPosing.md`](../../AgentDocs/DrsXrGame/HandPosing.md) | `UDrsHandAnimInstance`, `DrsTrackedHandPose.h`, or the `ABP_Hand_*` or `AS_HandPose_*` assets |

## Aim poses

`UDrsAimPoseComponent` attaches to its hand's hand mesh, which it gets from the XR manager by its `Hand`, reads its aim socket through the joint lookup, and places itself each frame on a ray, such as for a laser pointer or the teleport beam. It doesn't know what it is used for. The ray starts at the socket and points between the direction from an estimated shoulder and the hand's forward axis, weighted per controller mode (taken from its hand mesh).

**`UDrsBodyComponent`** estimates the body's facing and shoulders, one per pawn, so that all its aims agree; without one an aim doesn't aim. It is a scene component, attached to the tracking origin (never the camera, whose pitch and roll it must not take): each tick (`TG_PostUpdateWork`) it moves itself midway between the shoulders, facing the body's direction (X forward, Z up), so that an avatar can attach to it. The aims get it from the XR manager (it is in the pawn's XR components), make its tick a prerequisite of theirs and read the shoulders from it. Its properties say where the shoulders are and which way the body faces. It takes the camera, hand meshes and motion controllers from the XR manager on its owner. `TowardsHands` uses the hands only while both controllers are tracked. The shoulders come from the camera's position and yaw, so aims need no replication: a remote pawn computes the same ray from the replicated head and hand transforms. Keep the estimate stateless for that reason (`HeadYawWithDeadZone` is the exception, kept for comparison).

How an aim behaves comes from its `UDrsAimPoseConfig` data asset: the weights and the smoothing. Aims for the same purpose share one, set where they are used (`BP_DrsPawn`): `/DrsXrGame/Configuration/DA_PointerAimConfig` and `DA_TeleportAimConfig`. It is read every frame, so it can be tuned during play. Without one, an aim uses the class defaults, which suit a pointer.

Debug drawing is off until the owner turns it on: the aim's `SetDrawDebug` draws its ray, axes and both blended directions, and the body component's `SetDrawDebug` the chosen hands' shoulders and the body's forward direction. DrsCore's pawn sets them from its console variables.

**`UDrsLaserPointerComponent`** is the laser pointer to attach to an aim: a beam traced along the aim's forward axis, from `StartOffset` ahead of it to the first hit on `TraceChannel` or `MaxLength`, with a dot at the hit (`HasHit`, `GetHit`). The beam is a camera-facing strip or a tube (`EDrsLaserBeamShape`) and the dot a disc on the surface or a sphere (`EDrsLaserDotShape`), from the meshes and the material (`/DrsXrGame/Laser/`, `M_LaserPointer` and the `SM_Laser*` meshes) set where it is used (`BP_DrsPawn`); without a material it isn't drawn. The material does the look: a bright core with a dark edge, fades at the start and before the hit, and widening with distance so the beam keeps its width on screen. It draws after the translucent hands (`TranslucentSortPriority` 1). It ticks after its parent so it follows the same frame's aim. It shows while at least one reason asks to show it (`SetLaserShown`, `ToggleLaserShown`) and none asks to hide it (`SetLaserHidden`), so it is off with no votes, fading over `FadeTime`. It doesn't follow its parents' visibility, but fades with its hand's hand mesh (from the XR manager, by its `Hand`) through `OnHandHiddenChanged`.

## Facing the user

**`UDrsFaceLocalUserComponent`** turns itself and its children each tick to face the local user's camera (from the local XR manager): about Z by `YawFactor`, and optionally about Y by `PitchFactor`, within limits relative to its rotation at BeginPlay, in world space or its parent's (`bLocalSpaceRotation`). Never about X. It is cosmetic: it doesn't tick on a dedicated server or replicate, nor, unless `bAllowLocalPawnOwner`, on the local user's own pawn.

## Joints and config lookups

- **`EDrsHandJoint`** (`DrsHandJoint.h`): the 26 tracked joints in `EHandKeypoint` order (static asserts keep them in step, so the two cast to each other), then the DRS sockets (wrist, palm, index tip, aim). `Drs::XrGame::GetParentHandJoint` gives the hierarchy, rooted at the wrist.
- **`UDrsHandJointLookup`**: one data asset per hand mesh, mapping each joint to a bone or socket name. A joint with no name, or a name the mesh lacks, falls back to its parent. Set `Mesh` on the asset so data validation checks the names.
- **`UDrsMotionControllerConfigLookup` and `UDrsTrackedHandConfigLookup`** (`Config/`): data assets of ordered entries. The first entry whose key matches the local device wins; an entry with an empty key goes last, as the default. Keys match on device name keywords (ignoring case), runtime names and, for controllers, interaction profiles and hands. A set field never matches an unknown value. A motion controller entry for both hands is authored for the left hand and mirrored for the right. An entry for one hand is mirrored for the other only as a last resort, when no entry matches that hand, the default included. To share an entry with the other hand ahead of the default, make it for both hands. Data validation warns about unreachable entries and ignored values.
- **Runtime names** are the arbiter's (`UDrsXrArbiterSettings::Runtimes`, plus `Android` for standalone devices, as `GetXrRuntimeType` reports them); the key's `RuntimeTypes` list offers them through `UDrsXrArbiterSettings::GetXrRuntimeOptions`.
- **The framework's lookups** are, with the aim configs, in `/DrsXrGame/Configuration`: `DA_MotionControllerConfig` and `DA_TrackedHandConfig`, set on the XR manager. Every motion controller entry uses `PalmSocket`, with no offset so far; the PICO entries say in their descriptions that theirs still needs checking on the device. The config has no aim pose fields, since aim is procedural.

## Console variables

All of DrsXrGame's console variables are in `DrsXrGameDebug.h`, so code and future debug menus find them in one place: the debug ones in `Drs::XrGame::Debug` (`DebugControllers`, `DebugHands` and `HandPoseCapture`), and `Drs::XrGame::HandTranslucencyMode`, which a project sets per device. Its other settings are properties of the components. Add new variables there, with the DrsBase wrappers (`Drs::TConsoleVar`, `Drs::FHandConsoleVar`), which register themselves and are cheap to read every frame. Name them `Drs.XrGame.<Name>`.

## Settings

`UDrsXrGameSettings` (Project Settings > DRS > XR Game) holds what every component shares, so that no component needs a property for it. It is the plugin's own config file (`Config = DrsXrGame`): `Config/DefaultDrsXrGame.ini` holds the defaults, and a project's file of the same name overrides it and is where Project Settings writes, so no path is in code. For now it holds `HandCollisionRenderMaterial`, the material of the hand collision view (the default is `/DrsCommonAssets/Materials/M_DebugRender`). It is loaded when the view is first shown. A soft reference isn't cooked by itself: a project that ships the view must cook the material (for example through Directories to Always Cook). Add a setting here only when it is shared; a per-component choice stays a property.

## Tests

`DrsXrGameTests` holds `Drs.XrGame.*`, none needing a headset: key matching, first-match order, validating the XR components, hand mirroring, the joint hierarchy and keypoint mapping; `Drs.XrGame.HandMesh.Votes` (hide, colour and transform-control votes, and no collision while hidden); `Drs.XrGame.HandPose` (fitting a mesh to tracked joints and smoothing them); and `Drs.XrGame.HandPoseMirror` (mirroring a pose between two hands and back). The tests build their hands in code rather than loading content; data validation checks the assets instead. A test can't be named after another test plus a dot (`HandPose.Mirror` beside `HandPose`): the runner then treats the first as a group and drops it.
