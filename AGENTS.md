# AGENTS.md

Guidance for AI assistants working in this repository. **Before working in a folder, read its `AGENTS.md` and those of the folders above it,** if your tool has not loaded them already.

## What this repo is

DrsXrFramework is an XR framework for Unreal Engine 5.8, built as layered plugins. It targets Meta Quest (over Link and standalone Android), with Pico as a cross-platform test case. It never builds on its own: a host project includes it as a submodule at `Plugins/DrsXrFramework`. Development and tests happen in [DrsXrTestProject](https://github.com/DrStevenWright/DrsXrTestProject).

- **`DrsCore` is the entry point.** Its `.uplugin` lists every other framework plugin, so a project enables only `DrsCore`. When you add a plugin, add it to `Game/DrsCore/DrsCore.uplugin`.
- The framework must not depend on any host project or on the host's dev-only tooling (such as the MCP tooling in DrsXrTestProject).
- **No vendor plugins in this repo.** Vendor XR plugins (such as the private MetaXR fork) live in host projects and may be absent. The framework calls OpenXR directly, and never links a vendor plugin or lists one in a `.uplugin`. The XR arbiter starts an integrated vendor plugin's modules only when they fit the device (see [`XrArbiter.md`](AgentDocs/DrsXrPlatform/XrArbiter.md)).
- **The engine settings a host project needs** for XR rendering and Android/Quest packaging are in [`Docs/ProjectSettings.md`](Docs/ProjectSettings.md). When a change makes the framework depend on another project setting, add it there.

## Commands

Run from this repo's root; each exits 1 on a violation:

```
powershell -ExecutionPolicy Bypass -File Tools/CheckLayers.ps1
powershell -ExecutionPolicy Bypass -File Tools/CheckNaming.ps1
powershell -ExecutionPolicy Bypass -File Tools/CheckTestOnly.ps1
powershell -ExecutionPolicy Bypass -File Tools/CheckAgentFiles.ps1
```

`CheckLayers.ps1` checks the layer rules: run it after changing a `.Build.cs` or `.uplugin` dependency. `CheckNaming.ps1` checks the DRS spelling: run it after adding a `Category`, `ClassGroup`, settings class or `.uplugin`. `CheckTestOnly.ps1` checks that `Drs::CounterfeitBadge` stays in test modules (see `Docs/Testing.md`): run it after changing tests or badged functions. `CheckAgentFiles.ps1` finds any `CLAUDE.md` or `CLAUDE.local.md`, in the framework or the folders above it, that would stop Claude Code reading the `AGENTS.md` files, and broken links in the `AGENTS.md` and `AgentDocs/` files; it warns about files that are too large. Run it after changing any of them. Bootstrap runs it too, as a warning.

Build from the **host project's** root. Bootstrap fetches submodules, finds the engine from the `.uproject`'s `EngineAssociation` (launcher install or registered source build), generates project files and, with `-Build`, builds `<Project>Editor` Win64 Development. Options: `-EngineDir <path>`, `-SkipSubmodules`, `-ProjectFile <path>`.

```
powershell -ExecutionPolicy Bypass -File Plugins/DrsXrFramework/Tools/Bootstrap.ps1 -Build
```

Run the tests through the host project: the command is in [`Docs/Testing.md`](Docs/Testing.md#running-the-tests).

`Tools/CheckXrRuntime.ps1` checks which desktop OpenXR runtime DRS selects; see [`XrArbiter.md`](AgentDocs/DrsXrPlatform/XrArbiter.md).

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

## AGENTS.md files

This file covers the whole framework. Each layer folder has its own for what belongs in that layer, and some plugins have their own (currently `Common/DrsInput`, `Game/DrsCore`, `GameSupport/DrsXrGame` and `Platform/DrsXrPlatform`), as do two modules: `DrsXrGameEditor` and `DrsXrArbiter`. What belongs in them is in [`Conventions/Documentation.md`](Conventions/Documentation.md).

- **Give a plugin an AGENTS.md once it has something non-obvious:** load-order or platform limits, a rule that spans files, a project-facing contract such as config paths, or a design decision a reader of one file would miss. Placeholders don't need one. Add new ones to the list above.
- **Each level adds only what is specific to it.** Refer to a parent's rule rather than repeat it. Tool-enforced facts stay in `Tools/LayerRules.json` and this file.
- **Long reference goes in `AgentDocs/<Plugin>/`,** linked from the plugin's AGENTS.md with when to read it.
- **Links go one way.** Both kinds of file may point to source and `Docs/`, but source, config comments, READMEs and `Docs/` never point to them. Setup steps and other text for people go in `Docs/`.
- **Keep them current.** When a change makes an AGENTS.md or `AgentDocs/` file wrong (a moved class, a new dependency, a changed load phase), update it in the same commit.

## Conventions

The shared conventions are [DevConventions](https://github.com/DrStevenWright/DevConventions), a submodule at `Conventions/`. `Docs/` adds what is specific to this framework, and [`Branding.json`](Branding.json) sets the brand values.

- **Code style:** [`Conventions/UnrealCpp.md`](Conventions/UnrealCpp.md) and [`Docs/CodingConventions.md`](Docs/CodingConventions.md). In short: Epic's standard with the `Drs` prefix, except that arguments and locals are camelCase with no `b`, and every code file starts with the MIT copyright line.
- **Git:** [`Docs/GitWorkflow.md`](Docs/GitWorkflow.md), which builds on [`Conventions/GitWorkflow.md`](Conventions/GitWorkflow.md). In short: Conventional Commits (`feat(core): summary`); no breaking-change markers while the major version is 0; no AI attribution; squash merges; a host's submodule pointer moves only after the framework PR merges, to the squash commit on `main`.
- **Tests:** [`Conventions/UnrealTesting.md`](Conventions/UnrealTesting.md) and [`Docs/Testing.md`](Docs/Testing.md). In short: test settled decisions and contracts, not wiring; don't reorganise code to test it, and leave code in flux untested on purpose. Use `IMPLEMENT_SIMPLE_AUTOMATION_TEST`, or a spec (`BEGIN_DEFINE_SPEC`) for many independent scenarios, with `EditorContext | ProductFilter`, inside `#if WITH_DEV_AUTOMATION_TESTS`, named `Drs.<Plugin>.<Area>`, in a `DeveloperTool` module ending in `Tests` inside the plugin (model: `Base/DrsBase/Source/DrsBaseTests`). Tests that need a world, PIE or a device are opt-in.
- **New conventions** go in DevConventions unless they name something only this repo has; see "Where a new rule goes" in [`Conventions/README.md`](Conventions/README.md). Ask when unsure.
- **Hands are `EDrsHand` and `EDrsHandMask`** from `DrsBase`, never `EControllerHand`. `EDrsHand` is exactly one hand; the mask selects which hand(s) something applies to. The engine's `AnyHand` converts to `Both`. Convert to `EControllerHand` with `Drs::ToControllerHand`, and only at the engine calls that need it.
