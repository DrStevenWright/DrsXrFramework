# DrsCore

The framework's entry point: the game classes, and the pawn where features are put together.

- **`DrsCore.uplugin` lists every other framework plugin,** so that enabling `DrsCore` enables the whole framework.
- **Forward-declare feature types in public headers** and include them in `.cpp` files, with their modules as private dependencies, so that projects don't pull in every feature's headers. The exception is `DrsXrGame`, whose `IDrsXrComponentsInterface` the pawn implements.
- **Each game class has a Blueprint in `Content/`** (`BP_DrsPawn` for `ADrsPawn`) for asset defaults that C++ shouldn't hard-code. `BP_DrsGameMode` points at the other Blueprints; the C++ `ADrsGameMode` keeps the C++ classes. Give a new game class a Blueprint, and wire it in.
- **The Blueprints are a project-facing contract:** host config refers to them by path. If you rename or move a Blueprint or game class, add a redirector (assets) or a `CoreRedirects` entry (classes), or list it under "Host project updates" in the PR (see [`Conventions/GitWorkflow.md`](../../Conventions/GitWorkflow.md)).
- **`/DrsCore/Maps/FadeIn` fades the view in at the start of play.** Add it to a map as an always-loaded sublevel, locked in the Levels panel so that nothing is placed in it by mistake. Its level Blueprint waits for `UDrsXrGameLibrary::IsLocalPawnReady` before it fades in, and does nothing on a dedicated server.

## The pawn

`ADrsPawn` implements `IDrsXrComponentsInterface` to give the XR manager its components (see [`XrManager.md`](../../AgentDocs/DrsXrGame/XrManager.md)).

- **Add new features to the pawn as components,** rather than making features depend on each other.
- **Its origin is the floor,** so `ADrsGameMode` spawns it at the bottom of the player start's capsule, not at its centre. Place player starts standing on the floor.
- **It always spawns (`AlwaysSpawn`).** Its hands collide, so the engine's default would refuse to spawn it if they overlapped something at the player start.
- **Set its components' assets and configs on `BP_DrsPawn`.** The hand transforms for each controller mode are constants in `DrsPawn.cpp`. The motion controller config can override the controller one, but not the tracked-hand one.
- **Add input contexts and bindings in `SetupPlayerInputComponent`.** The engine calls it only for a locally controlled pawn, once the controller is known. Undo them in both `UnPossessed` and `EndPlay`.
- **The general controls (`IMC_GeneralControls`) map only device-agnostic keys, plus Esc,** and are bound by `ActionID`. Their context has a lower priority than `IMC_MotionController`.
- **On a controller mode change, clear the hand's laser votes:** a tracked hand can't untoggle the laser, and a trigger release may never arrive.
- **For engine-wide XR setup, check `!IsNetMode(NM_DedicatedServer)`,** not the controller. Only a client may do it, and the pawn may not be possessed yet at `BeginPlay`: players' pawns are at the start of play, but later ones, and those on clients, may not be.
