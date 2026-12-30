# Coding conventions

DrsXrFramework follows [`Conventions/UnrealCpp.md`](../Conventions/UnrealCpp.md), with the brand values in [`Branding.json`](../Branding.json), and adds:

## Naming

- `Tools/CheckNaming.ps1` checks the DRS spelling in categories, class groups and plugin descriptors.
- **A variable holding a `UDrsHandMeshComponent` is `HandMesh` or `handMesh`,** never `Hand` or `hand`, which mean an `EDrsHand` value.

## Files and folders

- When a module is split into modules, the layer checker then covers the dependencies between them.

## Enums

- Convert an enum value to text with `Drs::EnumToString` (`DrsBase/Utils/DrsEnumToString.h`), such as `*Drs::EnumToString(Hand)` in a log, rather than writing out the names, as in `(Hand == EDrsHand::Left) ? TEXT("left") : TEXT("right")`.

## Logging

- Log with `DRS_LOG(Category, Verbosity, "...", ...)`. It is `UE_LOG` that applies `TEXT()` to the format itself, so pass a plain string literal: `DRS_LOG(LogDrsCore, Log, "No HMD (%d)", value);`. It adds no prefix, and the category already names the message's source, so don't repeat it in the message.
- `DRS_CLOG(Condition, Category, Verbosity, "...", ...)` is the same for `UE_CLOG`.
- `DRS_LOG_ONCE` and `DRS_CLOG_ONCE` take the same arguments and log only the first time that call site is reached (for `DRS_CLOG_ONCE`, the first time its condition is true). They are thread-safe. Use them for messages in per-frame or per-call code that would otherwise flood the log.
- Use `DRS_LOG_GLOBAL(Verbosity, "...", ...)` for messages that belong to no single module. It logs to `LogDrs`.
- In a message about one user, above all in multiplayer code, name the user with `*Drs::Player::GetUserName(this)` (`DrsPlayerUtils/DrsPlayerUtils.h`), not the pawn's own name. It takes a pawn, one of its components, or an actor it owns. `DrsInput` can't use it, as Common plugins are independent.
- All `DRS_` log macros are single statements, so they work in an unbraced `if`/`else`.
- Use the `DRS_` macros everywhere, including modules that load at `EarliestPossible` (`DrsBase` has no startup code, so its macros are safe that early).
- `DrsXrArbiter` has real startup logic, so it has its own module class instead of `FDefaultModuleImpl`.
