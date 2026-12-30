# DRS XR Framework overview

| Milestone | Description | Status |
|---|---|---|
| DrsXrPlatform | XR cross-platform tools and abstraction layers. Controller detection and management. XR focus detection and management. Native hand-tracking and passthrough implementations. | v.0.1.0 |
| DrsInput | Device agnostic key forwarding and sensor handling. | v.0.1.0 |
| DrsXrGame | XR component configuration and management. Placeholder laser pointer. Idle mode | v.0.1.0 |
| DrsXrTestProject | Initial showrooms and asset creation skills | v.0.1.0 |
| AI conventions | Assistant-agnostic rules. Organisation and optimisation of AGENTS.md files. Health checks. | IN PROGRESS |
| Development conventions | Encode standards, conventions and style guidlines in AI rules. Compliance pass on DRS code. | IN PROGRESS |
| Documentation | Documentation structure. Initial documentation. Explore auto-documentation options. | IN PROGRESS |
| Project pipeline | CI builds. PR reviews | TBD |
| Dedicated server | Add support server build (both Linux and Windows) and add to testing pipeline | TBD |
| UE 5.9 | Switch target engine version to UE 5.9 | TBD |
| Desktop mode | DRS runnable without headset. Bespoke pawn class. User can move around the room using keyboard/mouse/gamepad. | TBD |
| DrsHaptics | Haptics utilities module. | TBD |
| DrsUserInterface | UI utilities module. Base UI interactor and widget classes (laser and touch). Placeholder game-level UI interactor classes and arbitration. Touch resistance. | TBD |
| DrsDebug | Slate-based debug menu architecture. Initial debug menus. | TBD |
| DrsLoadingScreen | DRS splash screen. Loading screen flow, hooked into map fade in. Initial splash screen. XR splash screens. Non-XR widget screens. | TBD |
| Pose Replication | Replicate user pose. Replicate hand pose. Intelligent throttling. Prediction/smoothing. Body tracking. Replication test showroom(s). | TBD |
| DrsAvatar | Floating head and torso meshes. Eyeblink. | TBD |
| DrsSpawn | Mappable spawn locations/areas. Spawn location selection and replication. HMD/Body compensation. Pawn readiness check during map fade-in. Showroom. | TBD |
| Laser/Cursors | Laser lock/deform/auto-show. Cursor interface (for laser and touch). Custom laser support. Polishing.| TBD |
| DrsLocomotion | Teleport manager. Teleport target interfaces. Replication. Arbitration. Control schemes. | TBD |
| DrsLocomotion: Movement | Continuous or staggered movement with replication. Rotation. Step back. Showroom. | TBD |
| DrsLocomotion: Teleporting | Teleport via preview beam. Collision checks. Beam locking/deformation. HMD/Body compensation. Showroom. | TBD |
| DrsLocomotion: Targets | Teleport via selected target. Server travel. Group teleports. Showroom examples. Integrate with spawn system. | TBD |
| Gesture recognition | Framework for tracking hand pose characteristics and transforming these into identifiable gestures and robust input keys. Implement teleport, motion, laser and UI interaction controls for tracked hands. | TBD |
| Passthrough integration | Showroom. | TBD |

Larger items still to be planned and broken down.

| Milestone | Description | Status |
|---|---|---|
| DrsInteraction | TBD | TBD |
| DrsAttachment | TBD | TBD |
| DrsTools | Screws, screw tools etc. | TBD |
| Collaboration tools | 3D drawing tool, whiteboards, etc. | TBD |
| Full body avatars | Hand IK. Motion matching. Calibration. Sitting/standing states. | TBD |
| Physics features | TBD | TBD |


