# Testing

DrsFramework follows [`Conventions/UnrealTesting.md`](Conventions/UnrealTesting.md), and adds:

- `Base/DrsBase/Source/DrsBaseTests` is the example test module to follow. Most of `DrsBaseTests` is simple tests.
- `Drs.XrPlatform.ControllerMonitor` and `Drs.Base.VoteSystem` are specs.
- The run command is under Commands in the root `CLAUDE.md`.
- The framework has no test yet that needs a world, PIE or a device. The first one adds the shared opt-in switch and documents it here.
