# Music-Player · architecture

Inspected [71e38326d3](https://github.com/YoungLionOrganization/Music-Player/commit/71e38326d3e0c686a73e4a3ce8f3670e6050feda) on main. Read [agent rules](AGENTS.md) before editing. Use the IDs in the [roadmap](ROADMAP.md#verification-plan) to select the relevant section.

## System boundary

A host-owned C++ player supplies the playback session to default and extension shells. The registry manages contributions. Platform adapters connect transport controls to that same session.

**Local references** — [AGENT.md](AGENT.md), [docs/plugin-sdk.md](docs/plugin-sdk.md), [ROADMAP.md](ROADMAP.md).

**Verification entry point** — Build out of tree. Run queue and transition tests, then the Linux MPRIS reference-tone check or the affected Android device workflow.

Each section identifies the implementation or distribution surface and the behavior to preserve. The two checks are acceptance criteria. They do not certify the baseline.

## 1. Playback continuity

[src/Player.cpp](src/Player.cpp) · [tests/player-queue.cpp](tests/player-queue.cpp)

Shell changes must preserve queue identity, position and playback state.

### 1.1 Baseline

Switch shells while playing a reference tone and compare queue and position.

### 1.2 Boundary case

Fail shell initialization and return to the bundled shell without losing the session.

## 2. Extension lifecycle

[src/Plugins.cpp](src/Plugins.cpp) · [src/Catalog.cpp](src/Catalog.cpp)

Registry changes affect executable code. Compatibility, provenance and local paths must be resolved before activation.

### 2.1 Baseline

Register, disable and remove a test contribution and inspect state after restart.

### 2.2 Boundary case

Reject a duplicate ID or unsafe entry path and keep the previous manifest usable.

## 3. Android controls

[src/AndroidMediaSession.cpp](src/AndroidMediaSession.cpp) · [src/AndroidAudioOpen.cpp](src/AndroidAudioOpen.cpp)

A provider-backed item must retain useful metadata while the system session tracks the active player.

### 3.1 Baseline

Compare system controls and displayed metadata for a provider track on a device.

### 3.2 Boundary case

Cancel a scan during decoding and verify the active queue remains responsive.
