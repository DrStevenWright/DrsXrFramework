# DrsXrFramework

A cross-platform multiplayer XR framework for Unreal Engine 5.8, built as a collection of layered plugins.

## Version and compatibility

| | |
|---|---|
| Framework version | 0.1.0 (pre-release) |
| Unreal Engine version | 5.8 |
| Targets | Developed for Meta Quest 3 (Link, Steam VR, Android), with tools and architecture designed to support multiple hardware targets in a single build. |
| Setup scripts | Windows PowerShell |

## Documentation

For full documentation, including the mission statement, roadmap and architectural details, see the DRS XR Framework overview:
- [Overview](Docs/Overview.md)

## Using the DRS XR Framework

### Try it in the test project

[DrsXrTestProject](https://github.com/DrStevenWright/DrsXrTestProject) is the host project for development and tests. A clean, production-ready host project will be provided when the framework is more advanced.

```
git clone --recurse-submodules https://github.com/DrStevenWright/DrsXrTestProject.git
cd DrsXrTestProject
powershell -ExecutionPolicy Bypass -File Plugins/DrsXrFramework/Tools/Bootstrap.ps1 -Build
```

### Add it to your own project

1. From the root of your C++ project's repo, add the framework as a submodule:

   ```
   git submodule add https://github.com/DrStevenWright/DrsXrFramework.git Plugins/DrsXrFramework
   ```

2. Enable the `DrsCore` plugin in your `.uproject`. (This is the entry point that enables the whole framework.)
3. Fetch nested submodules, generate project files and build:

   ```
   powershell -ExecutionPolicy Bypass -File Plugins/DrsXrFramework/Tools/Bootstrap.ps1 -Build
   ```

4. Set up your project's config:
   - [Input classes and mapping context](Common/DrsInput/CLAUDE.md#what-a-project-must-set-up)
   - [Game mode and game instance](Game/DrsCore/CLAUDE.md)
   - [XR rendering and Android/Quest packaging](Docs/ProjectSettings.md)

## Licence

MIT. See [LICENSE](LICENSE).
