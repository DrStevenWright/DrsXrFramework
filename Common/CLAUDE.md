# Common layer

Code for one area each, such as maths, graphics or input. Modules here depend only on Base (`DrsBase`) and engine modules.

**Belongs here:** stateless helpers and utilities, and low-level systems the GameSupport systems rely on. Today:
- `DrsInput`: a wrapper around Enhanced Input (custom triggers and modifiers, mapping contexts, the device-agnostic motion controller keys and input component, and the tracked-hand gesture keys);
- `DrsCommonAssets`: a content-only plugin for assets that several plugins and projects share, such as the `Curve_FadeIn` and `Curve_FadeOut` view fade curves in `Curves/`;
- `DrsUtilities`: `DrsMathUtils` (`Drs::Math`), `DrsPlayerUtils` (`Drs::GetUserName`, which names a pawn's user in logs) and `DrsGraphicsUtils` (e.g. `DrsDebugColours`, and `UDrsViewFadeLibrary`, a full-screen fade and passthrough holdout drawn by a scene view extension, which unlike the other helpers keeps global state).

**Doesn't belong here:** code that needs XR or platform APIs, or builds on other framework layers. Put it in `Platform/` or `GameSupport/`.

- **Common plugins are independent of each other.** The checker rejects one Common plugin depending on another (such as input on haptics), but modules inside one plugin may depend on each other (`DrsGraphicsUtils` on `DrsMathUtils`). If two plugins need each other, merge them or move the shared part down to Base.
- **Content lives in `DrsCommonAssets`,** so code plugins stay code-only. The exception is `DrsInput`, whose input assets belong with its code (see its CLAUDE.md for them and the project settings they need). Shared assets go in `DrsCommonAssets` even when only a higher layer uses them today, so a lower plugin can use them later.
- Add a new area as a module inside `DrsUtilities` (listed in `DrsUtilities.uplugin`), not a new plugin, unless it needs its own engine plugin dependencies.
