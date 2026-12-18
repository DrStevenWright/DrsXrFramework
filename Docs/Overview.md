# DRS XR Framework overview

The DRS XR Framework is an (in development) cross-platform multiplayer XR framework and development API based upon the Unreal Engine. This is essentially a personal hobby project, building on the things I learned as a professional developer of enterprise XR applications. If it is of some use to people for their own projects, then so much the better. I am also using this project to explore ways in which AI can assist with system development and validation.

## Development pillars

The following are the key goals and development pillars followed by this project.

### XR (not VR)

The DRS framework targets XR simulations and experiences that include (but are not limited to) VR. The framework should support both VR and AR/passthrough. The framework should support both physical motion controllers and tracked hands.

### Cross-platform

The DRS framework should support as many devices, runtimes and XR vendor plugins as possible within a single build per platform (Windows, Android, Linux), and without compromising the feature set. It should not be necessary to have separate builds targeting different devices. Experiences based on the DRS framework should run in both tethered and standalone modes, and should also be operable without a headset.

### Multiplayer

The DRS framework should support active collaboration between users, responsive and glitch-free interactions even under high-latency conditions, handling for disconnection, reconnection and late-join.

### Flexibility

The DRS framework should not be limited to a specific domain. The technology should be generic and flexible enough that it can be applied to any target domain.

### Extensibility

The DRS Framework should provide a starting point that developers can build upon. To that end, it should be highly (and safely) customisable.

### Simplicity

The DRS framework should be well-documented and easy to understand and use. Creating basic content should be extremely straightforward, with the more advanced features easily discoverable.

### Scaleability (complexity)

The DRS framework should provide primitive units of functionality that can be composed into increasing layers of sophistication and complexity.

### Scaleability (performance)

The DRS framework should use minimal network accesses and expensive CPU operations to achieve its functionality and desired quality level. Options should be provided to distribute load over time.

### Validation

The DRS framework should provide test maps and validation tooling to support automated validation of the core functionalities. Human involvement should be required only for visual and mmersive assessments.

## Roadmap

A rough list of milestones to follow:

| Milestone | Description | Status |
|---|---|---|
| DrsXrPlatform | XR cross-platform tools and abstraction layers; controller detection and management; XR focus detection and management; native hand-tracking and passthrough implementations. | DONE |
| DrsInput | Device agnostic key forwarding and sensor handling. | DONE |
| DrsXrGame: First implementation | | DONE |
| DrsXrFramework: Project organisation | Development standards and conventions; documentation; AI rules; Server/Linux builds; CI/PR review flow; | IN PROGRESS |
| DrsHaptics | | TBD |
| DrsUserInterface | | TBD |
| DrsDebug | | TBD |
| DrsLoadingScreen | | TBD |
| DrsXrGame: Replication | | TBD |
| DrsXrGame: Avatar | | TBD |
| DrsCore: Desktop mode | | TBD |
| DrsXrTestProject: Showrooms | | IN PROGRESS |
| DrsSpawn | | TBD |
| DrsXrGame: Laser pointer | | TBD |
| DrsLocomotion: First implementation | | TBD |
| DrsLocomotion: Movement | | TBD |
| DrsLocomotion: Teleporting | | TBD |
| DrsLocomotion: Teleport targets | | TBD |
| DrsLocomotion: Motion matching | | TBD |
| DrsLocomotion: Warping | | TBD |
| Gesture recognition | | TBD |
| Passthrough integration | | TBD |
| Physics integration | | TBD |

Larger items still to be planned.

| Milestone | Description | Status |
|---|---|---|
| DrsInteraction | | TBD |
| DrsAttachment | | TBD |
| DrsTools | | TBD |
| Collaboration tools | | TBD |

## Project structure

The DRS framework is a collection of plugins organised into well-defined layers, to prevent the code descending into a mess as it grows and evolves. DRS plugins may only depend on plugins from the lower-level layers, all the way down to the _Base_ layer, which may only depend on the engine. The exception is the _Game Support_ layer - plugins within that layer can depend on one another, just not cyclically.

`Tools/CheckLayers.ps1` enforces the rules, as layed out in [`Tools/LayerRules.json`](../Tools/LayerRules.json).

![The framework's layers, from Base at the top to Game and Content at the bottom, with arrows pointing from each layer to the layers it depends on](Images/layers.svg)

| Layer | Folder | Plugins | Description 
|---|---|---|---|
| Base | `Base/` | `DrsBase` | Utilities and types that are global in scope and not tied to any one particular domain. |
| Common | `Common/` | `DrsUtilities`, `DrsInput` | Utilities and types, grouped by domain (e.g. Maths, Graphics, Haptics, Input...) |
| Platform | `Platform/` | `DrsXrPlatform` | OpenXR-based systems and cross-platform infrastructure. |
| GameSupport | `GameSupport/` | `DrsXrGame`, `DrsInteraction`, `DrsLocomotion`, `DrsSpawning` | Systems corresponding to the application's main runtime features. |
| Game | `Game/` | `DrsCore` | Main game classes, and communication between otherwise independent plugins. |

### Conventions

DrsXrFramework follows [DevConventions](https://github.com/DrStevenWright/DevConventions), included at `Docs/Conventions/`, with its own additions for [code](CodingConventions.md), [Git](GitWorkflow.md) and [testing](Testing.md), and its brand values in [`Branding.json`](../Branding.json).

### Tools

General Unreal tools:
- [UE Test Tool](https://github.com/DrStevenWright/DrsUnrealTools/blob/main/Tools/UETestTool/README.md)

Project-specific tools:
TBD

Claude tools:
TBD

