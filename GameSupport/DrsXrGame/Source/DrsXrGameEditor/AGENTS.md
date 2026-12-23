# DrsXrGameEditor: hand pose tools

This editor module makes one-frame hand pose sequences, for the controller poses and fixed poses.

- **Capture:** turn on `Drs.XrGame.HandPoseCapture` and press the spacebar in play with tracked hands. The hand shows unstretched, so what the user sees is what is saved: only the bone rotations, on the mesh's own bone lengths.
- **New poses aren't added to revision control.** Add them yourself.
- **Mirror to Other Hand,** a Content Browser action on animation sequences, saves the other hand's copy beside each one. It finds the hand from the sequence's skeleton and the two joint lookups in the settings, and swaps `_L` and `_R`, or `Left` and `Right`, in the name.
- **Settings:** Project Settings > DRS > Hand Pose Tools (`UDrsXrGameEditorSettings`), saved in the project's `DefaultEditor.ini`. Sounds mark the countdown because on-screen text is hard to see in a headset.
- Make fine adjustments in the Animation Editor, by rotating a bone on the preview and keying it.
