# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repo is

DrsXrFramework is an XR framework for Unreal Engine 5.8, built as layered plugins. It targets Meta Quest (over Link and standalone Android), with Pico as a cross-platform test case. It never builds on its own: a host project includes it as a submodule at `Plugins/DrsXrFramework`. Development and tests happen in [DrsXrTestProject](https://github.com/DrStevenWright/DrsXrTestProject).

- **`DrsCore` is the entry point.** Its `.uplugin` lists every other framework plugin, so a project enables only `DrsCore`. When you add a plugin, add it to `Game/DrsCore/DrsCore.uplugin`.
- The framework must not depend on any host project or on the host's dev-only tooling (such as the MCP tooling in DrsXrTestProject).
- **No vendor plugins in this repo.** Vendor XR plugins (such as the private MetaXR fork) live in host projects and may be absent. The framework calls OpenXR directly, and never links a vendor plugin or lists one in a `.uplugin`. The XR arbiter starts an integrated vendor plugin's modules only when they fit the device (see `Platform/DrsXrPlatform/CLAUDE.md`).
- **The engine settings a host project needs** for XR rendering and Android/Quest packaging are in [`Docs/ProjectSettings.md`](Docs/ProjectSettings.md). When a change makes the framework depend on another project setting, add it there.

## Commands

Run from this repo's root; each exits 1 on a violation:

```
powershell -ExecutionPolicy Bypass -File Tools/CheckLayers.ps1
powershell -ExecutionPolicy Bypass -File Tools/CheckNaming.ps1
powershell -ExecutionPolicy Bypass -File Tools/CheckTestOnly.ps1
```

`CheckLayers.ps1` checks the layer rules: run it after changing a `.Build.cs` or `.uplugin` dependency. `CheckNaming.ps1` checks the DRS spelling: run it after adding a `Category`, `ClassGroup`, settings class or `.uplugin`. `CheckTestOnly.ps1` checks that `Drs::CounterfeitBadge` stays in test modules (see `Docs/Testing.md`): run it after changing tests or badged functions.

Build from the **host project's** root. Bootstrap fetches submodules, finds the engine from the `.uproject`'s `EngineAssociation` (launcher install or registered source build), generates project files and, with `-Build`, builds `<Project>Editor` Win64 Development. Options: `-EngineDir <path>`, `-SkipSubmodules`, `-ProjectFile <path>`.

```
powershell -ExecutionPolicy Bypass -File Plugins/DrsXrFramework/Tools/Bootstrap.ps1 -Build
```

Run the tests through the host project. `RunTests` takes a name prefix, so a full test name (e.g. `Drs.Base.Version`) runs one test. In the editor: Tools > Session Frontend > Automation, filter on `Drs`.

```
UnrealEditor-Cmd.exe <host>.uproject -ExecCmds="Automation RunTests Drs; Quit" -unattended -nullrhi -nosplash
```

`Tools/CheckXrRuntime.ps1` checks which desktop OpenXR runtime DRS selects; see `Platform/DrsXrPlatform/CLAUDE.md`.

## Layers

From lowest to highest; a module may depend only on lower layers. `Tools/CheckLayers.ps1` enforces this from `Tools/LayerRules.json`, where the longest matching folder path decides a plugin's layer.

| Layer | Folder | Contents |
|---|---|---|
| Base | `Base/` | `DrsBase`: logging, the framework version, generic helpers and the hand enums |
| Common | `Common/` | `DrsInput` (Enhanced Input wrapper), `DrsUtilities` (maths and graphics helpers) and `DrsCommonAssets` (shared content): plugins that need only the engine and `DrsBase` |
| Platform | `Platform/` | `DrsXrPlatform`: the XR platform API over OpenXR, the XR arbiter and passthrough |
| GameSupport | `GameSupport/` | `DrsXrGame` (hand meshes, aim poses and XR config lookups), `DrsInteraction`, `DrsLocomotion`, `DrsSpawning`: game systems built on the layers below |
| Game | `Game/` | `DrsCore`: the game classes, and where otherwise independent GameSupport plugins talk to each other |

The checker also enforces:
- **Same-layer dependencies** follow the layer's `SameLayer` policy: `Plugin` (the default) allows them between modules of one plugin, `Any` allows any (GameSupport), `None` allows none. Anything else needs an `AllowedSameLayer` entry (`"A -> B"`); an entry the policy already allows is an error.
- The module graph and the plugin graph (`.uplugin` dependencies plus cross-plugin module dependencies) have no cycles.
- A layer's `MaxPlugins` limits its plugin count: Base is the single plugin `DrsBase`.
- A module that uses another framework plugin's module lists that plugin in its own `.uplugin`.
- A `.uplugin` never lists a plugin from a higher layer.
- A `*Tests` module may depend on any module in its own plugin, whatever the policy.

Dependencies on engine modules are not checked.

## CLAUDE.md files

This file covers the whole framework. Each layer folder has a CLAUDE.md for what belongs in that layer, and some plugins have their own (currently `Common/DrsInput`, `Game/DrsCore`, `GameSupport/DrsXrGame` and `Platform/DrsXrPlatform`). Claude Code loads a subfolder's file only when it works in that folder.

- **Give a plugin a CLAUDE.md once it has something non-obvious:** load-order or platform limits, a rule that spans files, a project-facing contract such as config paths, or a design decision a reader of one file would miss. Placeholders don't need one. Add new ones to the list above.
- **Each level adds only what is specific to it.** Refer to a parent's rule rather than repeat it. Tool-enforced facts stay in `Tools/LayerRules.json` and this file.
- **Keep them current.** When a change makes a CLAUDE.md wrong (a moved class, a new dependency, a changed load phase), update it in the same commit.

## Conventions

The shared conventions are [DevConventions](https://github.com/DrStevenWright/DevConventions), a submodule at `Docs/Conventions/`. `Docs/` adds what is specific to this framework, and [`Branding.json`](Branding.json) sets the brand values.

- **Code style:** [`Docs/Conventions/UnrealCpp.md`](Docs/Conventions/UnrealCpp.md) and [`Docs/CodingConventions.md`](Docs/CodingConventions.md). In short: Epic's standard with the `Drs` prefix, except that arguments and locals are camelCase with no `b`, and every code file starts with the MIT copyright line.
- **Git:** [`Docs/GitWorkflow.md`](Docs/GitWorkflow.md), which builds on [`Docs/Conventions/GitWorkflow.md`](Docs/Conventions/GitWorkflow.md). In short: Conventional Commits (`feat(core): summary`); no breaking-change markers while the major version is 0; no AI attribution; squash merges; a host's submodule pointer moves only after the framework PR merges, to the squash commit on `main`.
- **Tests:** [`Docs/Conventions/UnrealTesting.md`](Docs/Conventions/UnrealTesting.md) and [`Docs/Testing.md`](Docs/Testing.md). In short: test settled decisions and contracts, not wiring; don't reorganise code to test it, and leave code in flux untested on purpose. Use `IMPLEMENT_SIMPLE_AUTOMATION_TEST`, or a spec (`BEGIN_DEFINE_SPEC`) for many independent scenarios, with `EditorContext | ProductFilter`, inside `#if WITH_DEV_AUTOMATION_TESTS`, named `Drs.<Plugin>.<Area>`, in a `DeveloperTool` module ending in `Tests` inside the plugin (model: `Base/DrsBase/Source/DrsBaseTests`). Tests that need a world, PIE or a device are opt-in.
- **New conventions** go in DevConventions unless they name something only this repo has; see "Where a new rule goes" in [`Docs/Conventions/README.md`](Docs/Conventions/README.md). Ask when unsure.
- **Hands are `EDrsHand` and `EDrsHandMask`** from `DrsBase`, never `EControllerHand`. `EDrsHand` is exactly one hand; the mask selects which hand(s) something applies to. The engine's `AnyHand` converts to `Both`. Convert to `EControllerHand` with `Drs::ToControllerHand`, and only at the engine calls that need it.
