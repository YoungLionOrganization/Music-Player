# YoungLion Music Player

YoungLion Music Player is a Qt music player targeting Linux, Windows and macOS desktops and Android phones, tablets and TVs. Qualify each target separately; a build does not prove real playback support. Read [the roadmap](ROADMAP.md) for current delivery gates and [the SDK notes](docs/plugin-sdk.md) before changing extension behavior.

- Keep playback, persistence, and plugin registration in C++. Pass the same narrow player and plugin interfaces to the default shell and to extension shells.
- Use Qt Quick Controls Material and the YoungLion theme tokens. Check compact and wide layouts, keyboard focus, touch targets, and reduced motion before accepting interface changes.
- Treat external QML and native libraries as trusted executable code. Validate package metadata and local entry paths before registration. Keep a way to return to the bundled shell.
- Build out of tree. The root CMake project builds the runtime. Qt Design Studio can retain its own generated project files.
- Use `MAJOR.MINOR.PATCH` for application and plugin releases. Keep concrete product release identifiers in release automation and distribution metadata. Organize the roadmap by acceptance gates.
- Report platform support only after running the relevant workflow on the target. Record remaining gaps in the roadmap.
- Commit completed changes frequently in small, focused commits. Keep unrelated local changes out of each commit.

## Product-specific invariants

- Root runtime remains C++17 / Qt 6.8 and Qt Quick Controls Material unless an approved compatibility change requires otherwise. Keep the host-owned session independent of QML, media-session adapters, visualizers, optional catalog and Resonance Studio.
- Both playback decks follow the same output routing and master gain. Preserve queue entry identity and user transport intent across seek, transition, route change, shell switch and failure. Distinguish fade/crossfade/mix from genuine sample-continuous gapless playback. Validate audible artifacts with real audio, not just gain math.
- Library, saved playlists and current queue are separate ownership boundaries. Use worker-owned database connections, transactional storage, bounded paged models, metadata/artwork caches and conservative source reconciliation. Never delete audio on playlist or library edits. Preserve intentional duplicates and legacy plugin snapshot APIs.
- Android permission grants, provider URIs, audio focus, noisy route and foreground service must be qualified on actual devices. The service controls the existing Qt engine; do not promise playback after force-stop or process death. Direct APK and store executable-extension rules remain separate.
- Visualizers use actual decoded PCM; smoothing changes presentation only. Suspend inactive analysis, release inactive rendering resources, preserve static artwork/low-power fallback and measure device budgets. Keep theme, localization, keyboard/touch/D-pad and accessible controls consistent.
- Local executable QML/native extensions are trusted code, not sandboxed. Require provenance, compatibility, safe activation, fallback and explicit consent; optional catalog must not be required for local playback. Resonance Studio history is read-only and local; no copied audio, model load, mandatory process or server.
- No version/tag, release request, publisher, signing key, external distribution or store changes without explicit maintainer authorization. Exact artifact checks and actual target qualification remain independent of publication approval.

## Playback regression handoff

Use [AGENTS.md](AGENTS.md), [RULES.md](RULES.md) and [GOAL.md](GOAL.md) together. For a transport failure, record source kind, queue entry, active deck, generation, requested state, actual position and focus transitions without exposing private paths. Capture the last successful event before a stall. Verify audio and elapsed time separately. Keep physical-device results distinct from emulator and desktop findings.
