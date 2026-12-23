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

## Votes

- **What follows a hidden hand:** hiding sets the mesh's hidden-in-game flag and doesn't propagate. Tag a child component `MatchHandHiddenState` (`Drs::XrGame::HideWithHandTag`) to hide with the hand, or listen to `OnHandHiddenChanged`.
- The hide, colour and translucency votes can replicate (see [`XrManager.md`](XrManager.md)).

## Collision

- **Give every colliding shape in the physics asset Collision Enabled set to Query and Physics.** It overrides the component's setting, and the collision view still draws a shape that has none.
- **Give every body Skip Scale From Animation.** Otherwise a tracked hand's changing bone scale rebuilds the bodies every frame, which drops their contacts, so the hand barely pushes anything.
- **Use only capsules and spheres:** the collision view draws no other shape. The framework's hands have a capsule on the wrist and on every finger bone.

## Translucency

- **`Drs.XrGame.HandTranslucencyMode` sets it per device.** A project sets it by name in its device profiles.
- **The translucent material hides pixels behind the culling mesh's custom depth** (`UDrsCullingMeshComponent`), plus its `CullingDepthBias`, so that fingers don't show through each other.
- **On mobile this needs `r.Mobile.CustomDepthForTranslucency`** (on by default), at the cost of an extra render pass. It looks right on a Quest 3 with multiview and MSAA; the cost hasn't been measured.
