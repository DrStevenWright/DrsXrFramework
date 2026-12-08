# DRS XR Framework overview

The DRS XR Framework is an (in development) cross-platform multiplayer XR framework and development API based upon the Unreal Engine. This is essentially a personal hobby project, but if it is of some use to people for their own projects, then so much the better.

I am also using this project to explore ways in which AI can assist with system development and validation. Therefore much of the code may be AI-generated or AI-formatted, but ultimately the technology is all designed and reviewed by humans.

## Development pillars

The following are the key goals and development mindsets followed by this project.

### XR (not VR)

The DRS framework targets XR simulations and experiences that include (but are not limited to) VR. The framework should support both VR and AR/passthrough. The framework should support both physical motion controllers and tracked hands (or a combination of both).

### Cross-platform

The DRS framework should support as many devices, runtimes and XR vendor plugins as possible within a single build per platform (Windows, Android, Linux) without compromising the feature set. It should not be necessary to have separate builds targeting differernt devices. Experiences based on the DRS framework should run in both tethered and standalone modes, and also be operable without a headset.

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

The DRS framework should use minimal network accesses and expensive CPU operations to achieve its functionality and desired quality level. Options should bve provided to distribute load opver time.

### Validation

The DRS framework should provide test maps and validation tooling to support automated validation of the core functionalities. Human involvement should be required only for visual/immersion assessment.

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
| DrsXrTestProject: Showrooms | | TBD |
| DrsSpawn | | TBD |
| DrsXrGame: Laser pointer | | TBD |
| DrsLocomotion: First implementation | | TBD |
| DrsLocomotion: Movement | | TBD |
| DrsLocomotion: Teleporting | | TBD |
| DrsLocomotion: Teleport targets | | TBD |
| DrsLocomotion: motion matching | | TBD |

Longer term:

| Milestone | Description | Status |
|---|---|---|
| DrsInteraction | | TBD |
| DrsAttachment | | TBD |
| DrsTools | | TBD |
| Gesture recognition | | TBD |
| Passthrough | | TBD |
| Physics | | TBD |
| DrsLocomotion: Warping | | TBD |
| Collaboration tools | | TBD |


## Architecture

TBD

### Project structure

TBD

### Tools

TBD

### Layers

Each layer may depend only on the layers above it in this diagram. `Tools/CheckLayers.ps1` enforces the rules in [`Tools/LayerRules.json`](../Tools/LayerRules.json).

![The framework's layers, from Base at the top to Game and Content at the bottom, with arrows pointing from each layer to the layers it depends on](layers.svg)

| Layer | Folder | Plugins |
|---|---|---|
| Base | `Base/` | `DrsBase` |
| Common | `Common/` | `DrsInput`, `DrsUtilities` |
| Platform | `Platform/` | `DrsXrPlatform` |
| GameSupport | `GameSupport/` | `DrsXrGame`, `DrsInteraction`, `DrsLocomotion`, `DrsSpawning` |
| Game | `Game/` | `DrsCore`: the game classes, and the place where otherwise independent plugins talk to each other |

The rules for each layer and plugin are in its `CLAUDE.md`, starting with the root [`CLAUDE.md`](../CLAUDE.md).

### Conventions

DrsXrFramework follows [DevConventions](https://github.com/DrStevenWright/DevConventions), included at `Docs/Conventions/`, with its own additions for [code](CodingConventions.md), [Git](GitWorkflow.md) and [testing](Testing.md), and its brand values in [`Branding.json`](../Branding.json).

### More details

TBD

