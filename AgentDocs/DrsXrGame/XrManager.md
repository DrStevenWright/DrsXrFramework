# XR manager

`UDrsXrManagerComponent`, on the pawn, sets up the hands for the local user's controllers, gives other components the ones they need, and relays replicated hand calls.

## The pawn's components

- **All or nothing.** Every component in `FDrsXrComponents` is required. Each must be set for its hand and attached directly to its parent: the camera, body and motion controllers to the tracking origin, the hand mesh to its motion controller and the pointer aim to its hand mesh. If `Validate` finds a problem, the manager logs it and keeps none, so its getters return all of them or none.

## Starting and stopping

- **It sets up hands only for the pawn that a local player controls,** but it replicates on every pawn, local or remote, to relay hand calls. So don't skip or remove it on remote pawns. Check for a player: an AI controller is also local on the server and in standalone play.
- **There is one local manager** (`GetLocalXrManager`). One that starts stops the one before. A manager stops only then or at `EndPlay`, not when its pawn is unpossessed.

## Replication

- **Pass `replicate` to a hand's vote to share it.** Only the machine controlling the pawn can: from anywhere else, such as the server for another player's pawn, the call isn't replicated, with a warning.
- **Late joiners get the votes that were replicated,** from `FDrsHandReplicationData`, once (`COND_InitialOnly`) and without fades. Votes that each machine works out for itself, such as Untracked and Idle, aren't sent.
- **A new kind of replicated vote** needs its RPCs and its place in `FDrsHandReplicationData`, with votes kept in the order first cast. Its multicast must call `ApplyPendingHandReplicationData()` first.
