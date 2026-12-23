# Hands

`UDrsHandMeshComponent` is a `USkeletalMeshComponent` posed by `UDrsHandAnimInstance` (see [`HandPosing.md`](HandPosing.md)).

## Replacing the mesh

The assets are in `/DrsXrGame/Hands`. A replacement needs all of these, which data validation checks in part:

- **A separate mesh for each hand,** with its own skeleton and physics asset. Bone names differ by side (`left_wrist`, `right_wrist`…), hence a joint lookup per mesh.
- **The wrist bone** is the root's child at the origin, with X along the fingers and Z out of the back of the hand, the same axes as the OpenXR wrist joint. So a tracked hand sits on the wrist motion source with an identity transform.
- **Its own joint lookup, and an anim class** based on `UDrsHandAnimInstance` for its skeleton.
- **`JNT_Palm_SOCKET`** is where OpenXR puts the palm pose on a hand: on the palm's skin directly below the palm bone (1.67 cm, measured through the mesh), with the palm pose's axes. X runs along the fingers, and Y along the palm normal, out of the left palm and into the right one. Meta puts a Touch controller's palm pose inside its handle, about 0.5 cm below the palm's skin.
- **`Aim_SOCKET`** is parented to the wrist bone, between the index and thumb knuckles, so that finger tracking doesn't move it.
- **A material with a `Color` parameter, flagged "Used with Skeletal Mesh".** Without the flag it renders with the default material in cooked builds.
- **A physics asset** as described under Collision.

## Materials

Both hand materials have the parameters `Color` (the tint), `Opacity` (the material's own) and `Fade` (set by the hand, and multiplied into `Opacity`).

- **`M_Hand`, the default,** is Masked rather than translucent, so that a fade dithers it while it still writes depth. With MSAA the dither shows as a stipple during a fade.
  - It uses the Preintegrated Skin shading model, which works on mobile. That lights the hand more brightly than Default Lit and would turn a typical skin colour pale yellow, so the default tint is darker than real skin.
  - `SubsurfaceColor` and `SubsurfaceOpacity` have little effect on mobile.
- **`M_HandTranslucent`** has `Opacity` 0.65, and the Surface ForwardShading lighting mode, which lights it by its normals.
- **The default colour depends on the mode:** a skin tone while opaque, and a stylised blue while translucent, so that translucent hands don't depend on a skin tone.

## Votes

- **Hiding:** a hand is hidden while any reason hides it. Collision, `IsHandHidden` and `OnHandHiddenChanged` follow the votes at once; the mesh fades out first.
- **What follows a hidden hand:** hiding sets the mesh's hidden-in-game flag and doesn't propagate. Tag a child component `MatchHandHiddenState` (`Drs::XrGame::HideWithHandTag`) to hide with the hand, or listen to `OnHandHiddenChanged`.
- **An untracked hand hides itself,** and starts that way, so its bodies are first created in place and not at the pawn's origin.
- **Transform control:** while any reason has it, nothing moves the hand relative to its controller, a change of mode included.
- **Colour and translucency:** the newest reason's vote wins.
- The hide, colour and translucency votes can replicate (see [`XrManager.md`](XrManager.md)).

## Collision

- **Give every colliding shape in the physics asset Collision Enabled set to Query and Physics.** It overrides the component's setting, and the collision view still draws a shape that has none.
- **Give every body Skip Scale From Animation.** Otherwise a tracked hand's changing bone scale rebuilds the bodies every frame, which drops their contacts, so the hand barely pushes anything. The hand resizes its bodies itself, and only after a lasting change.
- **Use only capsules and spheres:** the collision view draws no other shape. The framework's hands have a capsule on the wrist and on every finger bone.
- **The bodies are kinematic,** moved by kinematic targets, so the hands push simulated objects. A move over `MaxHandPhysicsStep` in one update teleports them instead, so that a jump doesn't fling objects.
- **The constructor sets the collision responses,** so a host project needs no collision profile.
- **Only the local player's hands collide,** so that remote hands don't push objects or set off triggers on this machine. A hand without a pawn owner, as in a test, keeps its collision. Physics objects aren't replicated yet; if they are, the server's copy of a client's hands may need collision again.
- **`SetCollisionEnabled` sets what the hand has while shown;** a hidden hand has none.
- **The collision view (`SetShowCollision`)** works in shipping builds, so it uses instanced meshes and not debug drawing. It is independent of the mesh's visibility.

## Translucency

- **`Drs.XrGame.HandTranslucencyMode` sets it per device:** `OpaqueOnly`, `OpaqueByDefault` or `TranslucentByDefault` (the default). A project sets it by name in its device profiles. It is read-only, because hands make their translucent parts at BeginPlay or never.
- **The mode's default isn't a vote,** so nothing can withdraw it and it is never replicated. Each machine's copy of a hand starts as its own device's mode says, and `OpaqueOnly` ignores votes.
- **A switch happens while the hand is faded out,** so that it doesn't jump. A hidden hand just swaps.
- **Precache both materials, and the culling mesh's custom depth pass** (`CollectPSOPrecacheData`), so that the first switch doesn't stall the GPU.
- **`UDrsCullingMeshComponent` keeps fingers from showing through each other.** It copies the hand's pose and draws only into custom depth; the translucent material hides pixels behind that depth plus `CullingDepthBias`. It belongs to the owner, so the hand must destroy it.
- **On mobile this needs `r.Mobile.CustomDepthForTranslucency`** (on by default), at the cost of an extra render pass. It looks right on a Quest 3 with multiview and MSAA; the cost hasn't been measured.
