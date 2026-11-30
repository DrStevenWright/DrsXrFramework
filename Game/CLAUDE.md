# Game layer

The top layer, and the only one a project enables directly. Modules here may depend on every lower layer.

**Belongs here:** the game classes (GameMode, GameState, PlayerController, PlayerState, Pawn, GameInstance), and the code that connects GameSupport features that don't depend on each other. For example, interrupting an interaction when the player teleports listens to a locomotion event and calls into interaction, so neither plugin depends on the other. If one feature is a foundation for another, the second depends on the first in `GameSupport/` instead. Today: `DrsCore` (see its CLAUDE.md).

**Doesn't belong here:** features that could stand alone. Put them in `GameSupport/` and let `DrsCore` use them. Keep this layer thin: it assembles features and doesn't implement them.

- Nothing in the framework may depend on this layer; only host projects use it.
- Don't add another Game-layer plugin without a reason: same-layer dependencies would need an `AllowedSameLayer` entry, and every project enables only `DrsCore`.
