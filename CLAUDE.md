# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repo is

DrsFramework is an XR framework for Unreal Engine 5.8, built as a set of layered plugins. It targets Meta Quest (over Link and standalone Android), with Pico as a cross-platform test case. It never builds on its own: a host project includes it as a git submodule at `Plugins/DrsFramework`. Development and tests happen in [DrsTestProject](https://github.com/DrStevenWright/DrsTestProject).

`DrsCore` is the entry point. Its `.uplugin` lists every other framework plugin, so a project only enables `DrsCore`. **When you add a plugin, also add it to `Game/DrsCore/DrsCore.uplugin`.**

The framework must not depend on any host project or on the host's dev-only plugins (`Plugins/Dev/` in DrsTestProject, e.g. MCP tooling).

**No vendor plugins in this repo.** Vendor XR plugins (such as the private MetaXR fork) live in host projects, which enable them. The framework calls OpenXR directly and never links a vendor plugin; the XR arbiter starts an integrated vendor plugin's modules only when they fit the device (see `Platform/DrsXrPlatform/CLAUDE.md`).

## Commands

Check the layer rules (run from this repo's root; exits 1 on a violation). Run it after any change to a `.Build.cs` or `.uplugin` dependency:

```
powershell -ExecutionPolicy Bypass -File Tools/CheckLayers.ps1
```

Check the DRS spelling in categories, class groups and plugin descriptors (exits 1 on a violation). Run it after adding a `Category`, `ClassGroup`, settings class or `.uplugin`:

```
powershell -ExecutionPolicy Bypass -File Tools/CheckNaming.ps1
```

Build from the **host project's** root. Bootstrap fetches submodules, finds the engine from the `.uproject`'s `EngineAssociation` (launcher install or a registered source build), generates project files and, with `-Build`, builds `<Project>Editor` Win64 Development:

```
powershell -ExecutionPolicy Bypass -File Plugins/DrsFramework/Tools/Bootstrap.ps1 -Build
```

Options: `-EngineDir <path>`, `-SkipSubmodules`, `-ProjectFile <path>`.

Run the tests through the host project. They are UE Automation tests named `Drs.*`. `RunTests` takes a name prefix, so pass a full test name to run a single test (e.g. `Drs.Base.Version`):

```
UnrealEditor-Cmd.exe <host>.uproject -ExecCmds="Automation RunTests Drs; Quit" -unattended -nullrhi -nosplash
```

Check which desktop OpenXR runtime DRS selects on this machine (from the host project's root, after building the Editor target; no headset needed). It starts the project with `-game`, prints the DRS XR log lines and closes it; with `-Expect` it exits 1 on a different selection. See `Platform/DrsXrPlatform/CLAUDE.md` for what to expect:

```
powershell -ExecutionPolicy Bypass -File Plugins/DrsFramework/Tools/CheckXrRuntime.ps1 -Expect SteamVR
```

## Tests

Follow [`Docs/Testing.md`](Docs/Testing.md) for what to test, simple tests versus specs, and keeping tests fast. In short: test decisions and contracts, not wiring, and put hard-to-test logic behind a seam. Tests use `IMPLEMENT_SIMPLE_AUTOMATION_TEST`, or an Automation Spec (`BEGIN_DEFINE_SPEC`) for many independent scenarios, with `EditorContext | ProductFilter`, inside `#if WITH_DEV_AUTOMATION_TESTS`, named `Drs.<Plugin>.<Area>`. They live in a `DeveloperTool` module whose name ends in `Tests`, inside the plugin they test; `Base/DrsBase/Source/DrsBaseTests` is the example to follow. Tests that need a world, PIE or a device are opt-in.

## Layers

From lowest to highest. A module may depend only on lower layers. `Tools/CheckLayers.ps1` enforces this using `Tools/LayerRules.json`, where the longest matching folder path decides a plugin's layer.

| Layer | Folder | Contents |
|---|---|---|
| Base | `Base/` | `DrsBase`: logging (`LogDrs`, `DRS_LOG`), framework version (`DrsVersion.h`), object, enum, access badge, votable state and delegate helpers, and the hand enums `EDrsHand` and `EDrsHandMask`; `DrsBaseTests` |
| Common | `Common/` | Plugins that need only the engine and `DrsBase` and don't depend on each other, such as `DrsUtilities` (modules `DrsMathUtils`, `DrsGraphicsUtils` with the view fade) |
| Platform | `Platform/` | `DrsXrPlatform`: XR platform API over OpenXR (`UDrsXrPlatformLibrary`), the XR arbiter (`DrsXrArbiter`, which selects the desktop OpenXR runtime and the vendor plugin), OpenXR hand extensions and passthrough. |
| GameSupport | `GameSupport/` | The fundamental game systems built on the layers below: `DrsXrGame` (tracked hand meshes), `DrsInteraction`, `DrsLocomotion`, `DrsSpawning` (empty for now). Plugins here may depend on each other, as long as the graph is acyclic. |
| Game | `Game/` | `DrsCore`: game classes (GameMode/State, PlayerController/State, Pawn, GameInstance) and the place where otherwise independent GameSupport plugins talk to each other |

The checker also enforces these rules:
- Same-layer dependencies follow the layer's `SameLayer` policy: `Plugin` (the default) allows them between modules of the same plugin, `Any` allows any (GameSupport, whose features build on each other), and `None` allows none. Common uses `Plugin`, so its modules may depend on each other within a plugin, but its plugins can't depend on each other. Anything else must be listed in `AllowedSameLayer` (format `"A -> B"`); an entry the policy already allows is an error. The module graph and the plugin graph (`.uplugin` dependencies plus cross-plugin module dependencies) must both have no cycles.
- A layer's `MaxPlugins` limits its plugin count: Base is the single plugin `DrsBase`.
- A module that uses another framework plugin's module must list that plugin in its own `.uplugin`.
- A `.uplugin` must not list a plugin from a higher layer.
- A `*Tests` module may depend on any module in its own plugin, whatever the policy.

Dependencies on engine modules are not checked.

## CLAUDE.md files

The guidance is split by folder. This file covers the whole framework. Each layer folder (`Base/`, `Common/`, `Platform/`, `GameSupport/`, `Game/`) has a CLAUDE.md for what belongs in that layer, and some plugins have their own (currently `Common/DrsInput`, `Game/DrsCore` and `Platform/DrsXrPlatform`). Claude Code loads a subfolder's file only when it works on files in that folder.

- **Add a CLAUDE.md to a plugin as soon as it has something non-obvious:** load-order or platform limits, a rule that spans several files, a project-facing contract such as config paths, or a design decision that a reader of a single file would miss. A plugin that is still a placeholder doesn't need one. When you add one, update the list above.
- **Each level adds only what is specific to it.** Don't repeat a rule from a parent file; refer to it. Facts that a tool enforces (layer order, `AllowedSameLayer`) stay in `Tools/LayerRules.json` and this file.
- **Keep them current.** When a change makes a CLAUDE.md wrong, such as a moved class, a new dependency or a changed load phase, update that file in the same commit.

## Conventions

- **Code style:** follow [`Docs/CodingConventions.md`](Docs/CodingConventions.md), which covers naming, the file header, and logging. In short: Epic's standard with the `Drs` prefix, except that arguments and locals are camelCase with no `b`, and every code file starts with the MIT copyright line.
- **Git:** follow [`Docs/GitWorkflow.md`](Docs/GitWorkflow.md) for branch names, commit subjects, scopes, PR titles and descriptions, squash merging, and updating host projects. In short: Conventional Commits everywhere (`feat(core): summary`); no breaking-change markers while the major version is 0; and a host's submodule pointer moves only after the framework PR merges, to the squash commit on `main`.
