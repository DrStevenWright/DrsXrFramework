# DrsXrArbiter

**Read [`XrArbiter.md`](../../../../AgentDocs/DrsXrPlatform/XrArbiter.md) before changing this module.** It covers how the runtime and the vendor plugin are chosen, and when.

- **This module loads at `EarliestPossible`,** so don't touch `GEngine` or subsystems before `PostConfigInit`, or link `OpenXRHMD`. Use the OpenXR headers, `DrsBase` (`DrsBase.cpp` says why that is safe this early) and UObject types (the settings, and USTRUCTs as plain data) instead.
- **Run `Tools/CheckXrRuntime.ps1` after changing the runtime table, the locators or the selection.** `XrArbiter.md` lists the cases to run.
