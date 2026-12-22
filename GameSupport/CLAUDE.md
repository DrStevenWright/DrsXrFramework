# GameSupport layer

Reusable gameplay building blocks: components and world subsystems that a game assembles. Modules here may depend on Base, Common, Platform and each other.

**Belongs here:** one feature per plugin, usable on its own. Today:
- `DrsXrGame`: shared XR gameplay pieces: the XR manager (`UDrsXrManagerComponent`, with the `IDrsXrComponentsInterface` interface), the motion controllers (`UDrsXrMotionControllerComponent`), the hand meshes (`UDrsHandMeshComponent`), procedural aim poses (`UDrsAimPoseComponent`, configured by `UDrsAimPoseConfig` assets) with their shared body estimate (`UDrsBodyComponent`), the laser pointer (`UDrsLaserPointerComponent`), a component that turns to face the local user (`UDrsFaceLocalUserComponent`), and the hand joint and config lookups; its editor module, `DrsXrGameEditor`, captures and mirrors hand pose sequences. See its own CLAUDE.md.
- `DrsInteraction`: interaction (grabbing, pointing, using). Empty module for now.
- `DrsLocomotion`: movement and teleporting. Empty module for now.
- `DrsSpawning`: spawning. Empty module for now.

**Doesn't belong here:** code that wires several features together, or game classes such as pawns and game modes. That goes in `Game/DrsCore`.

- **Plugins here may depend on each other**; list every plugin you use in your `.uplugin`. Depend on a plugin only when yours genuinely builds on it. If two features only react to each other, connect them in `DrsCore` instead, so this layer doesn't become a tangle.
- XR types several features share go in `DrsXrGame`; types every layer needs, such as the hand enums, live in `DrsBase`.
- World subsystems override `DoesSupportWorldType` to choose which world types they run in.
