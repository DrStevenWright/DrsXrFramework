# Base layer

The lowest layer. Everything may depend on it, and it depends only on engine modules: `Core`, `CoreUObject`, and the `InputCore` headers for `EControllerHand` (nothing linked). The Blueprint module `DrsBaseBlueprint` also uses `Engine`.

**Belongs here:** framework-wide plumbing that every module needs, with no XR, gameplay or platform knowledge. Today that is the `DrsBase` plugin:

- **`DrsBase` module:**
  - `LogDrs` and the `DRS_LOG` macros (`DrsLog.h`), all taking a plain format literal;
  - the framework version (`DrsVersion.h`);
  - generic helpers: `Drs::GetDebugName`, `Drs::EnumToString`, `Drs::TBadge` (limits who can call a function to one class; tests can counterfeit any badge with `Drs::CounterfeitBadge`, see `Docs/Testing.md`), `TVotableState`, the vote systems (`DrsVoteSystem.h`), the console variable wrappers `TConsoleVar` and `FHandConsoleVar` (they use `IConsoleVariable::Set`, so no Engine dependency; `FHandConsoleVar` parses its value only when it changes, so both are cheap to read every frame), `Drs::CanDebugDraw` (`DrsDebug.h`, whether debug drawing shows, to skip preparing it) and `Drs::AsNative` for Blueprint-to-native delegates;
  - the hand types `EDrsHand` and `EDrsHandMask` (`DrsHand.h`), with `Drs::` conversions to and from `EControllerHand`. How to use them is under Conventions in the root AGENTS.md.
- **`DrsBaseBlueprint` module:** `UDrsHandLibrary` (Blueprint nodes and autocasts for the hand conversions), `UDrsBaseLibrary` (Blueprint queries about the session, build and platform: `IsPlayInEditor`, `IsEditorBuild`, `IsDevelopmentBuild`, `IsShippingBuild`, `IsPlatformAndroid`, `IsPlatformWindows`) and `UDrsVotable` (an `FName`-keyed `TVotableState` for Blueprint).

**Doesn't belong here:** anything only some modules need. Maths, graphics and similar helpers go in `Common/`; XR or engine-subsystem code goes in `Platform/` or higher.

- **`DrsBase` is the only plugin in this layer.** Don't use it as a dumping ground, and never move code here to break a dependency cycle higher up; fix the cycle in the layers above.
- Keep it small and stable: a change here rebuilds the whole framework, and an API change affects every module.
- Add new helpers to the `DrsBase` module, not a new module: each module here costs every consumer a dependency. The exception is Blueprint wrappers: `UBlueprintFunctionLibrary` is in `Engine`, which `DrsBase` must not depend on, so they go in `DrsBaseBlueprint` (which depends on `DrsBase`, `Engine` and `InputCore` and loads with the plugin).
- **`DrsBase` has no startup code** (`FDefaultModuleImpl`, static data only). That lets `DrsXrArbiter`, an `EarliestPossible` module, use it: the OS loads `DrsBase`'s DLL as an import of the arbiter's, before the module manager loads `DrsBase` at its own phase. Anything that needs startup work belongs in another module.
- `DrsBaseTests` is the model test module for the whole framework; keep it in line with `Docs/Testing.md`.
- The version in `DrsVersion.h` must match `VersionName` in every plugin's `.uplugin`.
