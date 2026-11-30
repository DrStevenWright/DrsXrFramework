# DrsFramework

An XR framework for Unreal Engine 5.8, built as a set of layered plugins.
`DrsCore` is the entry point: enabling it in a project enables the whole framework.

Targets: Meta Quest (Link and standalone Android), with Pico as a cross-platform test case.

## Layers

Each layer may depend only on the layers below it. `Tools/CheckLayers.ps1` enforces the rules in [`Tools/LayerRules.json`](Tools/LayerRules.json).

| Layer | Folder | Plugins |
|---|---|---|
| Game | `Game/` | `DrsCore`: the game classes, and the place where otherwise independent plugins talk to each other |
| GameSupport | `GameSupport/` | `DrsXrGame`, `DrsInteraction`, `DrsLocomotion`, `DrsSpawning` |
| Platform | `Platform/` | `DrsXrPlatform` |
| Common | `Common/` | `DrsInput`, `DrsUtilities` |
| Base | `Base/` | `DrsBase` |

The rules for each layer and plugin are in its `CLAUDE.md`, starting with the root [`CLAUDE.md`](CLAUDE.md).

## Conventions

DrsFramework follows [DevConventions](https://github.com/DrStevenWright/DevConventions), included at `Docs/Conventions/`, with its own additions in [`Docs/`](Docs) and its brand values in [`Branding.json`](Branding.json).

## Using it in a project

DrsFramework is added to a project as a submodule at `Plugins/DrsFramework`:

```
git clone --recurse-submodules https://github.com/DrStevenWright/DrsTestProject.git
cd DrsTestProject
powershell -ExecutionPolicy Bypass -File Plugins/DrsFramework/Tools/Bootstrap.ps1 -Build
```

Host project: [DrsTestProject](https://github.com/DrStevenWright/DrsTestProject) (development and tests).

## Licence

MIT. See [LICENSE](LICENSE).
