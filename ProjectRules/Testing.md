# Testing

DrsXrFramework follows [`Conventions/UnrealTesting.md`](../Conventions/UnrealTesting.md), and adds:

- `Base/DrsBase/Source/DrsBaseTests` is the example test module to follow. Most of `DrsBaseTests` is simple tests.
- `Drs.XrPlatform.ControllerMonitor` and `Drs.Base.VoteSystem` are specs.
- The test-only access token is `Drs::CounterfeitBadge<FOwner>()` (`DrsBase/Patterns/DrsCounterfeitBadge.h`), which makes the `TBadge` that a function restricted to `FOwner` takes. `Tools/CheckTestOnly.ps1` fails if the header or the name appears outside a `*Tests` module.
- The framework has no test yet that needs a world, PIE or a device. The first one adds the shared opt-in switch and documents it here.

## Running the tests

Run them through the host project, from its root. `RunTests` takes a name prefix, so a full test name (e.g. `Drs.Base.Version`) runs one test. In the editor: Tools > Session Frontend > Automation, filter on `Drs`.

```
UnrealEditor-Cmd.exe <host>.uproject -ExecCmds="Automation RunTests Drs; Quit" -unattended -nullrhi -nosplash
```
