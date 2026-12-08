# Testing

DrsXrFramework follows [`Conventions/UnrealTesting.md`](Conventions/UnrealTesting.md), and adds:

- `Base/DrsBase/Source/DrsBaseTests` is the example test module to follow. Most of `DrsBaseTests` is simple tests.
- `Drs.XrPlatform.ControllerMonitor` and `Drs.Base.VoteSystem` are specs.
- The run command is under Commands in the root `CLAUDE.md`.
- The test-only access token is `Drs::CounterfeitBadge<FOwner>()` (`DrsBase/Patterns/DrsCounterfeitBadge.h`), which makes the `TBadge` that a function restricted to `FOwner` takes. `Tools/CheckTestOnly.ps1` fails if the header or the name appears outside a `*Tests` module.
- The framework has no test yet that needs a world, PIE or a device. The first one adds the shared opt-in switch and documents it here.
