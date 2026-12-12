# Development roadmap

## Playback and extensions

- [x] Add a Material shell and a host-owned playback session with local files, HTTP(S) streams, a persistent queue and an SQLite folder library.
- [x] Register bundled, local QML and desktop native plugins through the same registry. Provide example shell and visualizer contributions.
- [x] Stage signed QML package downloads, restore QML registrations at startup and retain a previous manifest for recovery.
- [ ] Complete enable, disable and removal for every contribution type. Add native package installation and cleanup for unreferenced archives.
- [ ] Add SDK compatibility metadata, platform and ABI checks, dependency resolution and deterministic conflict handling. Add command and mini player contribution types. Page, source and settings panels already use the common registry.
- [ ] Test malformed manifests, unsupported packages, duplicate IDs, failed shell initialization and session continuity during live shell changes.
- [x] Save named playlists and append them to the active queue.
- [ ] Add background library scans with metadata extraction. Resolve moved or inaccessible media and verify state recovery after an interrupted scan.

## Media and device experience

- [x] Render waveform and spectrum from decoded samples. Offer a dedicated visualization view and a compact playback window.
- [ ] Move analysis and library scanning off the UI thread. Measure CPU use on a TV device.
- [ ] Verify touch interaction and storage access on Android phone and tablet. Connect playback to system media sessions, audio focus, headset controls and background playback.
- [ ] Build a TV layout with a complete D-pad focus path. Verify navigation, dialogs, back behavior and readable controls from typical viewing distance.
- [x] Exercise MPRIS playback requests on Linux and validate installation of the Plasma package.
- [ ] Verify live Plasma panel and desktop placements. Test installation on a clean Windows machine.
- [ ] Test independently built QML and native packages in a directly distributed Android APK. Use a separate store profile with bundled executable extensions and catalog-delivered data presets. Publish a compatibility matrix based on device results.

The Linux checks play a reference tone and switch to the alternate shell during playback.

## Public catalog

- [x] Build the self-hosted service with Django, PostgreSQL and Docker Compose. Support developer accounts, uploads, a moderation queue and rejection reasons.
- [x] Publish approved releases to a signed catalog index. Include artifact digests, platform and architecture selectors, and withdrawal state.
- [ ] Exercise key rotation and stale catalog handling. Verify Docker Compose and PostgreSQL deployment on a fresh server.
- [x] Connect desktop search and QML installation to the catalog. Verify the index signature and package digest before staging.
- [ ] Add package detail views, downgrade protection and automatic update checks. Verify that a corrupt update leaves the active shell available.
- [ ] Document server setup, backups, restore and signing key custody. Verify the full developer, moderator and player workflow on a fresh installation.

## Proposed delivery order

Use the linked checks to identify gaps first. If the current implementation already passes, record the evidence and skip the change. These proposals carry no release commitment.

1. Preserve active playback through fallback and live shell replacement. [Checks 1.1 and 1.2](ARCHITECTURE.md#L15-L27)
2. Complete disable, removal and ABI checks per contribution type. [Checks 2.1 and 2.2](ARCHITECTURE.md#L29-L41)
3. Qualify provider cancellation, session controls and TV navigation on actual devices. [Checks 3.1 and 3.2](ARCHITECTURE.md#L43-L55)

## Verification plan

Baseline `71e38326d3`. Read the [architecture preamble](ARCHITECTURE.md#system-boundary) and [agent rules](AGENTS.md). These proposed checks track evidence separately from feature delivery. Existing release plans and policies retain their priority.

Start with 1.1. Use its baseline for downstream comparisons. Within each group establish the normal case before the edge case. Record revision, environment, path, input and observed result beside each completed leaf. Keep partial work open and add child IDs without renumbering. Recheck parents after every change.

- [ ] 1.0 Playback continuity — [contract](ARCHITECTURE.md#L15-L19)
  - [ ] 1.1 Switch shells while playing a reference tone and compare queue and position. [Evidence criteria](ARCHITECTURE.md#L21-L23)
  - [ ] 1.2 Fail shell initialization and return to the bundled shell without losing the session. [Evidence criteria](ARCHITECTURE.md#L25-L27)

- [ ] 2.0 Extension lifecycle — [contract](ARCHITECTURE.md#L29-L33)
  - [ ] 2.1 Register, disable and remove a test contribution and inspect state after restart. [Evidence criteria](ARCHITECTURE.md#L35-L37)
  - [ ] 2.2 Reject a duplicate ID or unsafe entry path and keep the previous manifest usable. [Evidence criteria](ARCHITECTURE.md#L39-L41)

- [ ] 3.0 Android controls — [contract](ARCHITECTURE.md#L43-L47)
  - [ ] 3.1 Compare system controls and displayed metadata for a provider track on a device. [Evidence criteria](ARCHITECTURE.md#L49-L51)
  - [ ] 3.2 Cancel a scan during decoding and verify the active queue remains responsive. [Evidence criteria](ARCHITECTURE.md#L53-L55)
