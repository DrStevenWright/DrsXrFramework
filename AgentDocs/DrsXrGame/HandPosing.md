# Hand posing

A tracked hand is posed in C++, and a controller hand by an Anim Blueprint based on `UDrsHandAnimInstance`: the proxy's `Evaluate` returns false for a controller hand, so the engine runs the graph.

## Tracked hands

- **`UDrsHandMeshComponent::UpdateTrackedPose` works out the pose** before the animation update, and the proxy copies it in `PreUpdate`.
- **Bones are placed relative to the raw tracked wrist,** where the motion controller, and so the component, already is. That keeps the hand on its controller through the late update, and lets transform control move the whole hand.
- **The mesh is fitted to the hand** (`Drs::XrGame::TrackedHand`): each bone is scaled by the hand's thickness and stretched to reach the next joint. Thickness is the length of the four fingers against the mesh's, times `TrackedHandThickness`, which corrects a mesh plumper or slimmer than typical hands (0.95 on `BP_DrsPawn`).
- **The wrist bone is placed from the knuckles** (`bFitWristToKnuckles`), not at the runtime's wrist joint. Runtimes place the knuckles reliably but the wrist differently: Meta's sits about 1 cm up the forearm, which made the hand look long.
- **Capture mode** (`Drs.XrGame.HandPoseCapture`) shows the hand unstretched, as a captured pose looks, so its fingertips don't sit on the user's. It leaves the fingers' metacarpals at rest: the runtime's start elsewhere than the mesh's, and their tracked rotations would bunch the knuckles. The thumb's metacarpal moves, so it stays tracked. The variable is in the runtime module because the hand mesh reads it; the capture itself is an editor tool, in `DrsXrGameEditor`.
- **An untracked hand keeps its last pose,** and smoothing starts afresh when tracking returns.

## Controller hands

- **`UDrsHandAnimInstance` says what each part of the hand is doing** (`bIsThumbRaised`, `IndexFingerState`, `GripCurl`), and the Anim Blueprint decides how that looks. Keep poses, blends and timing out of the code, so that they can be tuned or replaced without it.
- **Without a trusted trigger sensor,** the index finger points while the grip is squeezed with the trigger released.
- **`/DrsXrGame/Hands/ABP_Hand_Base` is a template with no skeleton,** so one graph serves both hands. `ABP_Hand_L` and `_R` only set its pose variables to that hand's sequences (`/DrsXrGame/Hands/Poses/AS_HandPose_*`).
  - It has no update logic: the AnimGraph reads the finger states directly, and the blend nodes do the smoothing.
  - In the open hand, the Thumbs Up thumb is laid over Relaxed or Index Raised while the thumb is raised. In the closed hand, Point's whole index is laid over Fist or Thumbs Up. The fixed pose goes over everything, by `FixedPoseAlpha`.
  - The poses blend over 0.1 s, and `GripCurl` is interpolated at 18 per second. The thumb's layer has a blend depth of 4.
  - Its branch filters must name both hands' bones (the thumb metacarpals and index proximals), since each skeleton ignores the other's.
  - `GripCurl` blends an open hand (Relaxed, Index Raised or Ok) into a closed one (Fist, Thumbs Up or Point). A curled index switches the open hand to Ok whatever the thumb does, since a raised thumb over Ok matches no gesture.
  - A new pose is a variable and nodes in the template, set in each child. A different feel is another child, or another template.
- **A fixed pose (`SetFixedPose`) is for a hand holding a controller.** It is a one-frame `UAnimSequence` for that hand's skeleton. A tracked hand ignores it, and a mode change clears it. The framework ships none.
