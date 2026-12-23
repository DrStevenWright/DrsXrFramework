# XR manager

`UDrsXrManagerComponent`, on the pawn, sets up the hands for the local user's controllers, gives other components the ones they need, and relays replicated hand calls.

## The pawn's components

- **All or nothing.** Every component in `FDrsXrComponents` is required. Each must be set for its hand and attached directly to its parent: the camera, body and motion controllers to the tracking origin, the hand mesh to its motion controller and the pointer aim to its hand mesh. If `Validate` finds a problem, the manager logs it and keeps none, so its getters return all of them or none.
- **The manager attaches the palm, wrist and fingertip components** to the hand mesh's sockets, named by its joint lookup, so another hand mesh can name them differently.

## Starting and stopping

- **It sets up hands only for the pawn that a local player controls,** but it replicates on every pawn, local or remote, to relay hand calls. So don't skip or remove it on remote pawns. Check for a player: an AI controller is also local on the server and in standalone play.
- **`BeginPlay` isn't enough to start it.** `ReceiveControllerChangedDelegate` covers a pawn spawned later, a client whose controller hasn't replicated yet, and the user moving back to this pawn.
- **There is one local manager** (`GetLocalXrManager`). One that starts stops the one before. A manager stops only then or at `EndPlay`, not when its pawn is unpossessed.
- **Stopping forgets the controller type and the idle state,** so that a restart sets the hands up afresh.

## Setting up a hand

- **Only the hands whose controller state changed are set up again.** While a controller's profile isn't known, its hand uses the default config, so that it doesn't keep another device's.
- **The config's offset mode places a controller hand:**
  - `PalmSocket` puts the mesh's palm socket on the motion controller, which follows the palm pose, then applies `PalmSocketOffset` in the palm pose's axes. The framework's entries all use it, with no offset.
  - `Override` uses `HandMeshOffset` directly.
  - `Pawn` keeps the pawn's transform.
- **`UDrsXrMotionControllerComponent`** follows the palm source with a controller and the wrist source with a tracked hand. It holds its last transform, with the late update off, while the app has no XR focus, and cancels an inertial tracking status that sticks on tracked hands.

## Idle

- **The user is idle while the app has no XR focus:** the system menu is open, or the headset is off, which also loses focus. Both hands hide with the Idle reason.
- **The idle state replicates,** so every machine hides an idle user's hands. The server also marks a user idle when a client's heartbeat stops, and restores their reported state at the next one. Hand-call RPCs count as heartbeats.

## Replication

- **Pass `replicate` to a hand's vote to share it.** Only the machine controlling the pawn can: from anywhere else, such as the server for another player's pawn, the call isn't replicated, with a warning.
- **The hand makes the call at once;** its manager sends a server RPC, which the server multicasts to every other machine.
- **Late joiners get the votes that were replicated,** from `FDrsHandReplicationData`, once (`COND_InitialOnly`) and without fades. Votes that each machine works out for itself, such as Untracked and Idle, aren't sent.
- **Apply that state before any hand change arriving by RPC.** An RPC in the packet that brings the pawn runs before that packet's OnReps, and changes keep arriving while a joining client waits for its world to begin play.
- A new kind of replicated vote needs its RPCs and its place in `FDrsHandReplicationData`, with votes kept in the order first cast.
