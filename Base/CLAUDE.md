# Base layer

The lowest framework layer. Everything else may depend on it, and it depends on no framework module, only on engine modules (`Core`, `CoreUObject`, and the `InputCore` headers for `EControllerHand`, with nothing linked from it; the Blueprint module `DrsBaseBlueprint` also uses `Engine`).

**Belongs here:** framework-wide plumbing that every module needs and that has no XR, gameplay or platform knowledge. Today that is the `DrsBase` plugin, with two runtime modules. `DrsBase` holds:

- the `LogDrs` category and the `DRS_LOG` macros (`DrsLog.h`: `DRS_LOG`, `DRS_CLOG`, their `_ONCE` variants and `DRS_LOG_GLOBAL`, all taking a plain format literal);
- the framework version (`DrsVersion.h`);
- generic helpers: `Drs::GetDebugName` (`DrsObjectUtils.h`), `Drs::EnumToString` (`DrsEnumToString.h`), `Drs::TBadge`, which limits who can call a function to one class (`DrsBadge.h`), `TVotableState` (`DrsVotableState.h`), the vote systems `TVoteSystemMax`, `Min`, `Average`, `Popular` and `MostRecent` for values that several systems vote on (`DrsVoteSystem.h`), the console variable wrappers `TConsoleVar` and `FHandConsoleVar`, which register a variable, read and set it, and broadcast its changes (`DrsConsoleVar.h`; setting uses `IConsoleVariable::Set`, so no Engine dependency) and `Drs::AsNative` for Blueprint-to-native delegates (`DrsDelegateUtils.h`);
- the hand types in `DrsHand.h`: `EDrsHand` (exactly left or right) and `EDrsHandMask` (none, left, right or both), with `Drs::` helpers to convert between them and the engine's `EControllerHand`. How to use them is under Conventions in the root CLAUDE.md.

The second module, `DrsBaseBlueprint`, holds `UDrsHandLibrary`, the Blueprint nodes and autocasts for those conversions, and `UDrsVotable`, the Blueprint-exposed votable state (an `FName`-keyed `TVotableState`).

**Doesn't belong here:** anything that only some modules need. Maths, graphics and similar helpers go in `Common/`; XR or engine-subsystem code goes in `Platform/` or higher.

- **`DrsBase` is the only plugin in this layer** (the checker enforces it; see Layers in the root CLAUDE.md). Don't use it as a dumping ground, and never move code here to break a dependency cycle higher up. Fix the cycle in the layers above.
- Keep it small and stable. A change here rebuilds the whole framework, and an API change affects every module.
- Add new helpers to the `DrsBase` module rather than a new module: a module here costs every consumer a dependency, and the helpers are small. The exception is `DrsBaseBlueprint`: `UBlueprintFunctionLibrary` lives in the `Engine` module, which `DrsBase` must not depend on, so Blueprint-facing wrappers for `DrsBase` helpers go in `DrsBaseBlueprint` (which depends on `DrsBase`, `Engine` and `InputCore`). Nothing needs to list it: it loads with the plugin.
- **`DrsBase` has no startup code** (`FDefaultModuleImpl`, static data only). That is what lets `DrsXrPlatform`'s `EarliestPossible` module, `DrsXrArbiter`, use it: the OS loads `DrsBase`'s DLL as an import of the arbiter's, before the module manager loads `DrsBase` at its own phase. Keep it that way; anything that needs startup work belongs in another module.
- `DrsBaseTests` is the example test module for the whole framework. Keep it in line with `Docs/Testing.md`.
- The framework version lives in `DrsVersion.h` and must match `VersionName` in the plugins' `.uplugin` files.
