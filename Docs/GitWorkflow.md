# Git workflow

DrsXrFramework follows [`Conventions/GitWorkflow.md`](../Conventions/GitWorkflow.md), and adds:

## Scopes

| Scope | Area |
|---|---|
| `base` | `Base/DrsBase` (logging, version, generic helpers) |
| `utilities` | `Common/DrsUtilities` |
| `input` | `Common/DrsInput` |
| `commonassets` | `Common/DrsCommonAssets` |
| `xrplatform` | `Platform/DrsXrPlatform`, including `DrsXrArbiter` |
| `xrgame` | `GameSupport/DrsXrGame` |
| `interaction` | `GameSupport/DrsInteraction` |
| `locomotion` | `GameSupport/DrsLocomotion` |
| `spawning` | `GameSupport/DrsSpawning` |
| `core` | `Game/DrsCore` |
| `base`, `common`, `platform`, `gamesupport`, `game` | Several plugins in one layer |
| `deps` | Module and plugin dependencies across the framework |
| `tools` | `Tools/` (`CheckLayers.ps1`, `CheckNaming.ps1`, `CheckTestOnly.ps1`, `CheckAgentFiles.ps1`, `Bootstrap.ps1`, `LayerRules.json`) |

## Commits

- Commits made before 2026-11-11 have no type prefix. Leave them as they are.

## Breaking changes

- The framework's major version is `FrameworkVersionMajor` in `Base/DrsBase/Source/DrsBase/Public/DrsBase/DrsVersion.h`. Host projects follow the framework's version.

## Pull requests

- Open framework PRs against DrsXrFramework `main`. The Testing section names `Tools/CheckLayers.ps1` and `Automation RunTests Drs` where they were run.
