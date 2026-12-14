# Common layer

Code for one area each, such as maths, graphics or input. Modules here depend only on Base (`DrsBase`) and engine modules.

**Belongs here:** stateless helpers and utilities, and low-level systems the GameSupport systems rely on. Today:
- `DrsInput`: a wrapper around Enhanced Input (custom triggers and modifiers, mapping contexts, the device-agnostic motion controller keys and input component, and the tracked-hand gesture keys);
- `DrsUtilities`: `DrsMathUtils` (`Drs::Math`) and `DrsGraphicsUtils` (e.g. `DrsDebugColours`, and `UDrsViewFadeLibrary`, a full-screen fade and passthrough holdout drawn by a scene view extension, which unlike the other helpers keeps global state).

**Doesn't belong here:** code that needs XR or platform APIs, or builds on other framework layers. Put it in `Platform/` or `GameSupport/`.

- **Common plugins are independent of each other.** The checker rejects one Common plugin depending on another (such as input on haptics), but modules inside one plugin may depend on each other (`DrsGraphicsUtils` on `DrsMathUtils`). If two plugins need each other, merge them or move the shared part down to Base.
- **`DrsInput` is the only Common plugin with content** (`CanContainContent`). See its CLAUDE.md for the content and the project settings it needs.
- Add a new area as a module inside `DrsUtilities` (listed in `DrsUtilities.uplugin`), not a new plugin, unless it needs its own engine plugin dependencies.
