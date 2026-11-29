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
