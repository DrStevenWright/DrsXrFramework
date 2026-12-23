# Hand posing

A tracked hand is posed in C++ (`UDrsHandMeshComponent::UpdateTrackedPose`), and a controller hand by an Anim Blueprint based on `UDrsHandAnimInstance`: the proxy's `Evaluate` returns false for a controller hand, so the engine runs the graph.

## Controller hands

- **`UDrsHandAnimInstance` says what each part of the hand is doing** (`bIsThumbRaised`, `IndexFingerState`, `GripCurl`), and the Anim Blueprint decides how that looks. Keep poses, blends and timing out of the code, so that they can be tuned or replaced without it.
- **`/DrsXrGame/Hands/ABP_Hand_Base` is a template with no skeleton,** so one graph serves both hands. `ABP_Hand_L` and `_R` only set its pose variables to that hand's sequences (`/DrsXrGame/Hands/Poses/AS_HandPose_*`).
  - It has no update logic: the AnimGraph reads the finger states directly, and the blend nodes do the smoothing.
  - In the open hand, the Thumbs Up thumb is laid over Relaxed or Index Raised while the thumb is raised. In the closed hand, Point's whole index is laid over Fist or Thumbs Up. The fixed pose goes over everything, by `FixedPoseAlpha`.
  - The poses blend over 0.1 s, and `GripCurl` is interpolated at 18 per second. The thumb's layer has a blend depth of 4.
  - Its branch filters must name both hands' bones (the thumb metacarpals and index proximals), since each skeleton ignores the other's.
  - `GripCurl` blends an open hand (Relaxed, Index Raised or Ok) into a closed one (Fist, Thumbs Up or Point). A curled index switches the open hand to Ok whatever the thumb does, since a raised thumb over Ok matches no gesture.
  - A new pose is a variable and nodes in the template, set in each child. A different feel is another child, or another template.
- **A fixed pose (`SetFixedPose`)** is a one-frame `UAnimSequence` for that hand's skeleton. The framework ships none.
