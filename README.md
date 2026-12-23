# DrsXrFramework

A cross-platform multiplayer XR framework for Unreal Engine 5.8, built as a collection of layered plugins.

## Version and compatibility

| | |
|---|---|
| Framework version | 0.1.0 (pre-release) |
| Unreal Engine version | 5.8 |
| Targets | Developed for Meta Quest 3 (Link, Steam VR, Android), with tools and architecture designed to support multiple hardware targets in a single build. |
| Setup scripts | Windows PowerShell |
| Claude Code (optional) | 2.1.277 or later. Earlier versions don't load the project's guidance for AI assistants. |

## Documentation

For full documentation, see the [DrsXrFramework documentation](Docs/Documentation.md).

## Using the DRS XR Framework

The framework is used through a host project, which includes it as a submodule at `Plugins/DrsXrFramework` with its settings already in place. Start from one of these:

- **[DrsXrProject](https://github.com/DrStevenWright/DrsXrProject)** to build your own project on the framework.
- **[DrsXrTestProject](https://github.com/DrStevenWright/DrsXrTestProject)** to try the framework or develop it. It adds the test and showroom maps.

Each one's README says how to clone and build it. [Project settings](Docs/ProjectSettings.md) lists what they set up and why.

## Licence

MIT. See [LICENSE](LICENSE).
