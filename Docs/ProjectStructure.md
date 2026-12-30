# DRS XR Framework: Project Structure

## DRS Repositories

TBD

### DRS XR Framework

TBD

### DRS XR Project

TBD

### DRS XR Test Project

TBD

### DRS XR Test Content

TBD

### DRS Unreal Tools

TBD

### DRS Claude Tools

TBD

### Dev Conventions

TBD

### AI

TBD

### Third Party

TBD

### Assets

TBD

---


DrsXrFramework follows [DevConventions](https://github.com/DrStevenWright/DevConventions), included at `Conventions/`, with its own additions for [code](../ProjectRules/CodingConventions.md), [Git](../ProjectRules/GitWorkflow.md) and [testing](../ProjectRules/Testing.md), and its brand values in [`Branding.json`](../Branding.json).


## DRS Project Layers
The DRS framework is a collection of plugins organised into well-defined layers, to prevent the code descending into a mess as it grows and evolves. DRS plugins may only depend upon plugins from the lower-level layers, all the way down to the _Base_ layer, which may only depend upon the engine. The exception to this rule is the _Game Support_ layer. Plugins within the Game Support layer can depend upon one another, just not cyclically.

`Tools/CheckLayers.ps1` enforces the rules, as layed out in [`Tools/LayerRules.json`](../Tools/LayerRules.json).

<p align="center">
  <img src="Images/layers.svg" title="The DRS XR framework's layers and dependemcy directions.">
</p>

| Layer | Folder | Plugins | Description 
|---|---|---|---|
| Base | `Base/` | `DrsBase` | Utilities and types that are global in scope and not tied to any one particular domain. |
| Common | `Common/` | `DrsUtilities`, `DrsInput` | Utilities and types, grouped by domain (e.g. Maths, Graphics, Haptics, Input...) |
| Platform | `Platform/` | `DrsXrPlatform` | OpenXR-based systems and cross-platform infrastructure. |
| GameSupport | `GameSupport/` | `DrsXrGame`, `DrsInteraction`, `DrsLocomotion`, `DrsSpawning` | Systems corresponding to the application's main runtime features. |
| Game | `Game/` | `DrsCore` | Main game classes, and communication between otherwise independent plugins. |

### ThirdParty

TBD

