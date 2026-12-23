# MP-02 — Playback Reliability, Performance, Library Architecture and Resonance Studio Integration

**Active** · Replaces MP-01 development. Preserve all MP-01 commits, implementations, diagnostic builds, test results and evidence. Physical Android acceptance is independently **PENDING**.

## 1. MP-01 handoff

Maintain [MANUAL_TESTS.md](MANUAL_TESTS.md) for #67, APK identification and generation, device procedures, focus, manual and automatic transitions, background playback, Bluetooth and wired routing, lock-screen controls, logs and expected results. Keep generated APKs outside Git. Preserve AGENT.md. Commit the handoff directly to main. Do not wait for physical evidence to develop or claim a device fix without it.

| Assignment | Architecture and roadmap families |
|---|---|
| 1–3 | 1, 3–5, 8, 12, 13, 18 |
| 4 | 6–8, 13, 19 |
| 5–6 | 6–9, 14, 24 |
| 7–8 | 1, 3–4, 10–13, 19 |
| 9 | 5–9, 12–14, 24 |
| 10–12 | 13, 18–20 and the evidence requirements of each selected leaf |

## 2. MP-02 — Playback engine reliability

Inspect the complete playback architecture and all
existing open issues before implementation.

Prioritize root causes and shared architectural defects.

Investigate and improve:

- Playback state machine
- Asynchronous media initialization
- First-frame and first-PCM handling
- Audio focus acquisition and recovery
- Playback interruption recovery
- Invalid media recovery
- Stalled playback detection
- Decoder initialization failures
- Seek accuracy and pending seeks
- Queue entry identity
- Concurrent playback operations
- Stale asynchronous callbacks
- Device disconnection and reconnection
- Output device changes
- Application suspension and restoration

Do not implement artificial seek workarounds to hide
the original Android playback defect.

## 3. Track transitions and queue management

Complete and verify:

- Manual Next and Previous
- Automatic end-of-track advancement
- Rapid repeated navigation
- Repeat One and Repeat All
- Shuffle consistency and history
- Queue persistence and restoration
- Queue reordering during playback
- Removal of currently playing entries
- Failed preload recovery
- Crossfade
- Fade in and fade out
- Gapless playback where genuinely supported
- Transition cancellation
- Volume consistency between decks

Distinguish true gapless playback from crossfade.

Review all relevant existing issues, particularly
#67 through #91.

Do not close issues requiring physical evidence
without the corresponding evidence.

## 4. Large music library performance

Optimize the application for libraries containing
1,000, 10,000 and 50,000 tracks.

Implement or improve:

- Asynchronous directory scanning
- Incremental library updates
- Background indexing
- SQLite query optimization
- Worker-owned database connections
- Batched transactions
- Lazy and paginated models
- Incremental search
- Duplicate detection
- File modification detection
- Missing file recovery
- Directory watcher coalescing
- Android MediaStore integration
- SAF URI handling
- Cancellation and interruption recovery

Avoid full library rescans whenever incremental
updates are sufficient.

Measure startup time, scanning duration, memory
consumption and UI responsiveness using reproducible
synthetic libraries.

Record before-and-after results.

## 5. Lazy metadata and artwork architecture

This is a high-priority owner requirement.

Do not eagerly load rich metadata for every track.

Load rich metadata only when:

- A track becomes active
- The user explicitly opens track details
- A visible UI element genuinely requires it

Release unnecessary rich metadata when the track
changes or its details are closed.

Keep lightweight searchable library information
separate from rich metadata.

Support and preserve where available:

- Embedded artwork
- Artist and album information
- Lyrics
- Synchronized lyrics
- Genre
- Composer
- Copyright information
- Track and disc numbers
- Audio technical information
- Custom metadata
- AI-generated music metadata
- Resonance Studio generation information

Use bounded artwork caches, asynchronous decoding,
thumbnail generation and stale-request cancellation.

Avoid retaining full-resolution artwork unnecessarily.

Never modify original audio files without an explicit
user action.

## 6. Resonance Studio integration

Improve automatic discovery and integration with
YoungLion Resonance Studio.

- Detect supported installation locations.
- Discover configurable output directories.
- Read completed generation records.
- Detect newly generated music automatically.
- Use event-driven updates where possible.
- Avoid importing incomplete generation jobs.
- Avoid duplicated tracks.
- Preserve stable track identities.
- Display actual song names instead of technical
  filenames when metadata is available.
- Display lyrics, artwork and generation information.
- Support safe playlist and queue integration.
- Handle moved, renamed and deleted files.
- Remain fully functional when Resonance Studio
  is absent, closed or uninstalled.

Keep this integration local and read-only by default.

Do not introduce mandatory servers, model loading or
background Resonance Studio processes.

Do not modify the Resonance Studio repository.
Coordinate through documented public contracts.

## 7. Audio output and resource optimization

Investigate platform-specific output and resource
management on Linux, Windows, macOS and Android.

Improve:

- Linux PipeWire and PulseAudio compatibility
- Output device selection
- Default output changes
- Device hot-plug behavior
- Audio route recovery
- Volume consistency
- Sample-rate conversion behavior
- Unnecessary decoder activity
- Background CPU consumption
- Memory retention
- Application startup performance
- Resource cleanup on shutdown
- Android battery usage

Preserve playback when switching interfaces,
visualizers or application pages.

## 8. Visualizer performance

Inspect the existing visualizer architecture.

- Use actual decoded PCM data.
- Bound FFT and analysis workloads.
- Suspend unnecessary processing.
- Stop rendering inactive visualizers.
- Release unused GPU resources.
- Avoid unnecessary CPU/GPU transfers.
- Support adaptive quality.
- Preserve low-power and static artwork modes.

Do not generate fake audio-reactive data.

## 9. UI/UX improvements

Preserve the existing YoungLion design language,
Qt Quick Controls Material and QML architecture.

Improve existing interfaces where necessary:

- Now Playing
- Queue management
- Library navigation
- Album and artist views
- Metadata details
- Lyrics presentation
- Search responsiveness
- Playlist management
- Audio output settings
- Android touch controls
- Desktop keyboard shortcuts
- Responsive layouts
- Accessibility

Avoid unnecessary redesigns and visual clutter.

Preserve existing user habits and functionality.

## 10. Automated verification

Use deterministic fixtures, real decoded audio
fixtures and automated platform tests.

Add regression tests for every meaningful fix.

Use Android emulators where available.

Test resource ownership, asynchronous operations,
queue transitions, metadata unloading and library
scalability.

Do not substitute simulated success for physical
device verification.

Record all remaining hardware-dependent checks
in MANUAL_TESTS.md.

## 11. Engineering rules

Read and follow:

- AGENT.md
- AGENTS.md
- RULES.md
- ARCHITECTURE.md
- ROADMAP.md
- GOAL.md

Update GOAL.md with the complete MP-02 assignment.

Map all requirements to existing architecture and
roadmap IDs. Add missing requirements when necessary.

Preserve existing architecture decisions unless
a justified improvement is required.

Use atomic and incremental Conventional Commits.

Review existing branches, pull requests and issues
before starting overlapping work.

Continue implementing actual functionality.
Do not complete the goal through documentation alone.

Never weaken tests, disable warnings or remove
functionality to obtain passing CI.

Do not publish releases, create tags or change
production distribution without explicit approval.

Do not introduce unrelated features or Local Link
development during this assignment.

## 12. Completion conditions

MP-02 development is complete only when:

- All required software implementations are delivered.
- Relevant automated tests pass.
- Performance measurements are recorded.
- Relevant GitHub Actions workflows finish successfully.
- Changes are verified on the intended remote branches.
- Architecture and roadmap documentation are current.
- Outstanding physical tests are independently
  documented in MANUAL_TESTS.md.

Physical Android acceptance remains a separate
owner-operated verification process.

Do not classify incomplete software implementation
as manual verification work.

When all MP-02 development requirements are satisfied,
replace GOAL.md with exactly:

```markdown
# Current goal

No current priority goal.
```

Commit and push the reset to main.
Verify the remote result and applicable CI.

Preserve MANUAL_TESTS.md and all verification evidence.

Mark the native Codex goal as complete and stop.

Do not automatically start LeoRadar or another goal.

Begin immediately. Do not stop after planning.
Continue autonomously and resume from verified
progress whenever usage limits are renewed.
