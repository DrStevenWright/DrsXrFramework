# Base layer

The lowest layer. Everything may depend on it, and it depends only on engine modules: `Core`, `CoreUObject`, and the `InputCore` headers for `EControllerHand` (nothing linked). The Blueprint module `DrsBaseBlueprint` also uses `Engine`.

**Belongs here:** framework-wide plumbing that every module needs, with no XR, gameplay or platform knowledge: logging, the framework version, generic helpers, the vote systems, the console variable wrappers and the hand types.

**Doesn't belong here:** anything only some modules need. Maths, graphics and similar helpers go in `Common/`; XR or engine-subsystem code goes in `Platform/` or higher.

- **`DrsBase` is the only plugin in this layer.** Never move code here to break a dependency cycle higher up; fix the cycle in the layers above.
- **Keep it small and stable:** a change here rebuilds the whole framework, and an API change affects every module.
- **Add new helpers to the `DrsBase` module,** not a new module: each module here costs every consumer a dependency. The exception is Blueprint wrappers, which go in `DrsBaseBlueprint`: `UBlueprintFunctionLibrary` is in `Engine`, which `DrsBase` must not depend on.
- **`DrsBase` has no startup code** (`FDefaultModuleImpl`, static data only). That lets `DrsXrArbiter`, an `EarliestPossible` module, use it: the OS loads `DrsBase`'s DLL as an import of the arbiter's, before the module manager loads `DrsBase` at its own phase. Anything that needs startup work belongs in another module.
- `DrsBaseTests` is the model test module for the whole framework; keep it in line with [`Docs/Testing.md`](../Docs/Testing.md).
- The version in `DrsVersion.h` must match `VersionName` in every plugin's `.uplugin`.
