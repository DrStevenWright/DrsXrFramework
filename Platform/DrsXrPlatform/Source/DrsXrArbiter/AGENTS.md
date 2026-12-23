# DrsXrArbiter

**Read [`XrArbiter.md`](../../../../AgentDocs/DrsXrPlatform/XrArbiter.md) before changing this module.** It covers how the runtime and the vendor plugin are chosen, and when.

- **This module loads at `EarliestPossible`,** so don't touch `GEngine` or subsystems before `PostConfigInit`, or link `OpenXRHMD`. Use the OpenXR headers, `DrsBase` (`Base/AGENTS.md` says why that is safe this early) and UObject types (the settings, and USTRUCTs as plain data) instead.
- **Keep the vendor and runtime tables in `Config/DefaultDrsXrPlatform.ini`,** not a plugin `Config/Game.ini`: the engine applies that over the project's `DefaultGame.ini`, so a project couldn't remove, reorder or edit entries.
- **Run `Tools/CheckXrRuntime.ps1` after changing the runtime table, the locators or the selection.** `XrArbiter.md` lists the cases to run.
