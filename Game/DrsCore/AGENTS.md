# DrsCore

The framework's entry point: the game classes, and the pawn where features are put together.

- **`DrsCore.uplugin` lists every other framework plugin,** so that enabling `DrsCore` enables the whole framework.
- **Forward-declare feature types in public headers** and include them in `.cpp` files, with their modules as private dependencies, so that projects don't pull in every feature's headers. The exception is `DrsXrGame`, whose `IDrsXrComponentsInterface` the pawn implements.
- **Each game class has a Blueprint in `Content/`** (`BP_DrsPawn` for `ADrsPawn`) for asset defaults that C++ shouldn't hard-code. `BP_DrsGameMode` points at the other Blueprints; the C++ `ADrsGameMode` keeps the C++ classes. Give a new game class a Blueprint, and wire it in.
- **The Blueprints are a project-facing contract:** host config refers to them by path. If you rename or move a Blueprint or game class, add a redirector (assets) or a `CoreRedirects` entry (classes), or list it under "Host project updates" in the PR, which isn't required before version 1.0.0 (see [`Conventions/GitWorkflow.md`](../../Conventions/GitWorkflow.md)).
- **`/DrsCore/Maps/FadeIn` fades the view in at the start of play.** Add it to a map as an always-loaded sublevel, locked in the Levels panel so that nothing is placed in it by mistake. Its level Blueprint waits for `UDrsXrGameLibrary::IsLocalPawnReady` before it fades in, and does nothing on a dedicated server.

## The pawn

`ADrsPawn` implements `IDrsXrComponentsInterface` to give the XR manager its components (see [`XrManager.md`](../../AgentDocs/DrsXrGame/XrManager.md)).

- **Add new features to the pawn as components,** rather than making features depend on each other.
- **Its origin is the floor,** so place player starts standing on the floor.
- **Set its components' assets and configs on `BP_DrsPawn`.** The hand transforms for each controller mode are constants in `DrsPawn.cpp`.
- **Add input contexts and bindings in `SetupPlayerInputComponent`.** The engine calls it only for a locally controlled pawn, once the controller is known. Undo them in both `UnPossessed` and `EndPlay`.
- **The general controls (`IMC_GeneralControls`) map only device-agnostic keys, plus Esc,** and are bound by `ActionID`. Their context has a lower priority than `IMC_MotionController`.
- **For engine-wide XR setup, check `!IsNetMode(NM_DedicatedServer)`,** not the controller: the pawn may not be possessed yet at `BeginPlay`.
