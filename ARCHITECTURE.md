# YoungLion Music Player — Architecture and engineering requirements

Audit baseline: `04070e30f856d17693da39ce4051f35c0760b0d2` (main, 2026-12-13). [v0.3.0](https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0) published 2026-12-05. [CI #311](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49031720587) failed Windows x64 CTest; other jobs succeeded. [CI #308](https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822) is historical green evidence, not current qualification. No new release is authorized.

## Shared preamble

Living engineering contract: read this preamble and only selected numbered requirement, ancestors and prerequisites from [ROADMAP.md](ROADMAP.md). [AGENT.md](AGENT.md) and [AGENTS.md](AGENTS.md) both apply. Source facts, old audit findings, target requirements and verified runtime results are distinct. Specialized docs retain exact behavior/evidence.

### System boundary

- Root CMake runtime uses C++17, Qt 6.8 Quick/Controls/Multimedia/Sql/Svg; Qt Design Studio generated project separate. Host-owned C++ Player, queue, persistence and plugin registry; QML Material shell and extensions are presentation.
- One session, two owned playback decks for transitions, shared output routing, independent analysis and system media controls. Do not replace playback to change shell or effect.
- Local library and playlists use SQLite; imports use worker-owned connections and bounded models, metadata and artwork. Source identity and availability are separate. Planned rich track metadata, cover and lyrics contract is 24.0; no audio deletion on playlist/library mutation.
- Existing Resonance Studio integration is read-only local history with watcher/debounce, independent apps. Planned opt-in YoungLion Local Link (23.0) is a separate LAN sharing boundary. Optional plugin catalog is Django/PostgreSQL + signed index/artifact validation; ordinary playback requires no server, account or network.
- Trusted external QML/native plugins execute with user permissions, not a sandbox. Safe mode, explicit approval, rollback and compatibility gates. Android direct APK/store profiles and all native targets qualified separately.

```mermaid
flowchart TD
  UI[QML shell / extensions] --> HOST[C++ Player / registry]
  SYS[MPRIS / Android media session / future adapters] --> HOST
  HOST --> QUEUE[Queue / playlist snapshot]
  HOST --> DECK[Two audio decks / output routing]
  DECK --> ANALYSIS[Bounded decoded PCM analysis]
  ANALYSIS --> VIS[Visualizer / low-power fallback]
  IMPORT[Local / SAF / MediaStore / Studio history] --> DB[Worker / SQLite / metadata / artwork]
  DB --> QUEUE
  DB --> UI
  CATALOG[Optional signed catalog] --> STAGE[Verify / stage / activate / rollback]
  STAGE --> UI
  HOST --> VIS
```

### Delivery and evidence policy

- P0: continuity, audio quality/safety, library integrity, Android lifecycle, plugin trust and release/CI correctness. P1: rendering, UX and integration after prerequisites. P2: future product direction, not an automatic version increment; governance always applies.
- Order: 1/4/5/3 → 6/7/8/9/19 → 10/11/12/13/14 → 2/15/16/17/18 → 20/21; critical security and CI work may run immediately, 22 throughout. Preserve current working paths; old issue may already have partial or full implementation.
- Reproduce all 60 open issue findings on current source; map each to one primary brief. Do not reimplement blindly, tick merely because source exists, or close tickets on documentation alone.
- Physical audio, Android device/TV, native build, emulator, synthetic model, installed package and signed catalog/release evidence are distinct. Record exact revision and actual output; no claim of gapless, artifact-free or fast playback without appropriate test.
- No automatic release, tags, package/store uploads, signing, secrets or authorization changes. Keep local-first, ad-free and independently usable; optional catalog and Studio integration must not become mandatory.

Primary references: [library performance](docs/library-performance.md), [Android profiling](docs/android-device-profiling.md), [Studio integration](docs/resonance-integration.md), [playlists](docs/playlists.md), [visualizer-first UX](docs/visualizer-first-ux.md), [SDK](docs/plugin-sdk.md), [catalog](docs/catalog.md), [release process](docs/releases.md), [installation](docs/installation/README.md), [license](LICENSE).


## 1.0 Playback continuity and host ownership

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/Player.h; MusicPlayerContent/App.qml; tests/player-queue.cpp; tests/startup.cmake.

One C++ Player owns playback, queue and persistent state; shells and platform controls are projections. Never replace the audio session to change appearance.

### 1.1 Switch shells during reference-tone playback

**Contract / acceptance:** Compare current queue entry, position, transport and gain before/after shell switch, with actual decoded audio.

### 1.2 Recover from failed shell initialization

**Contract / acceptance:** Return to bundled shell on load or runtime creation failure; retain session, queue, position and user choices.

### 1.3 Document current host contract

**Contract / acceptance:** SDK documentation declares shell required player/plugins properties and host-owned session.

**Baseline evidence only:** docs/plugin-sdk.md. No fresh execution is asserted.

### 1.4 Define authoritative playback state

**Contract / acceptance:** Separate stopped/loading/playing/paused/buffering/failed/ended, seekability and effective source; one transition owner, stale callbacks rejected.

### 1.4.1 Bound startup and stalled playback

Preserve the selected occurrence and user intent through asynchronous load.

#### 1.4.1.1 Enforce the playback inactivity deadline

Start a 15-second inactivity deadline only after focus. Valid PCM or forward position progress refreshes it. Repeated Play commands and unchanged positions must not extend it. Pause, focus interruption, stop and source replacement cancel the deadline. Cancel any pending decoder start when playback loses authorization, even if the backend reports a stopped deck during loading. A timeout releases playback intent and exposes an explicit retry on the same entry.

#### 1.4.1.2 Verify startup and recovery on physical Android

Follow [manual acceptance](MANUAL_TESTS.md) for the affected MP3 and control tracks. Record first audible output, position, focus changes and the timing and result of any explicit retry. Never seek to disguise [#67](https://github.com/YoungLionOrganization/Music-Player/issues/67).

### 1.4.2 Expose authoritative session state

Player owns the [seven session states](docs/plugin-sdk.md#playback-state). Preserve Play intent through transient focus loss and distinguish natural queue end from Stop. Publish the selected occurrence, effective decoder URL and seekability together. Reject stale seeks, focus responses and retired deck notifications. During loading and buffering Android reports buffering and MPRIS reports paused so client clocks hold their position. Both report stopped at queue end. Android reports errors and MPRIS reports stopped on failure.

### 1.5 Qualify local audio formats and backend

**Contract / acceptance:** Use known real WAV/FLAC/MP3/Ogg/AAC fixtures where supported; check decoder errors, duration, sample rate, channel count and seek behavior; report unavailable codecs.

### 1.5.1 Verify local formats on Linux with Qt FFmpeg

Generate temporary three-second WAV, FLAC, MP3, Ogg Vorbis and AAC/M4A tones. Require the expected decoded sample rate and channel count before and after a paused seek to 1500 ms, duration within 150 ms and advancing playback on each side. Report missing codecs and reject a malformed WAV without producing PCM. See the [format tests](tests/local-formats.py).

### 1.5.2 Handle estimated MP3 durations

For [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71), compare CBR and VBR with Xing, VBRI and missing headers against decoded duration. Measure seek landing at 10%, 50% and 90% on Android file and content sources. Keep the slider, media session and restored position consistent when the estimate is unreliable. Avoid full-library decoding, source rewrites and premature playback termination.

#### 1.5.2.1 Verify selected local MP3 duration

For the selected local .mp3 file, count complete Layer III frames on a cancellable worker. Limit the scan to 64 MiB and 250000 frames. Reject stale results and retain backend timing for indexed, constant-rate, oversized or unrecognized inputs. For confirmed unindexed VBR, publish the counted duration. A difference over 150 ms disables seeks, offset persistence and automatic transitions based on the estimate. Sequential playback and pause remain available.

#### 1.5.2.2 Qualify Android MP3 sources and seek landing

Keep [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71) open for provider access and physical Android results. Compare actual decoded seek positions with requested positions for CBR, Xing, VBRI and unindexed VBR on file and content sources. Record unavailable seeks explicitly. Verify the slider, session and restored position together.

### 1.6 Preserve session restoration

**Contract / acceptance:** Persist queue, selected entry, position, volume and modes safely; restore without unexpected autoplay or changing saved playlists.

#### 1.6.1 Restore the local session without autoplay

Preserve the selected occurrence, playback settings and independent playlists across a cold restart. Keep a pending offset through checkpoints while the source loads. Apply it only to the same valid selection when ready and within duration. Stop and explicit navigation take precedence. Discard offsets belonging to filtered entries, invalid indices or completed tracks.

#### 1.6.2 Verify Android provider restoration

Follow [manual acceptance](MANUAL_TESTS.md) for [#68](https://github.com/YoungLionOrganization/Music-Player/issues/68). Cold restart with MediaStore and SAF content, including a delayed provider. Check the exact selection, a stationary saved position and audible continuation after Play. Replace the entry during loading and confirm the old offset never reaches the new selection.

### 1.7 Handle corrupted queue entries

**Contract / acceptance:** Mark missing/unreadable/invalid tracks; bounded explicit skip or stop policy, no infinite retry or unexpected deletion.

**Issue:** [#8](https://github.com/YoungLionOrganization/Music-Player/issues/8) — Handle missing or corrupt queue entries without stalling playback. Reproduce on current source before implementing; the original audit may be stale.

#### 1.7.1 Stop on local decoder failure and retry by occurrence

Keep the failed entry selected after an active local decoder error and any provider fallback. Stop even under Repeat One or Repeat All. Preserve the outgoing track on speculative failure. Mark the affected occurrence in the [queue model](docs/plugin-sdk.md#playback-state) and expose Retry in the bundled shell. A user can retry or choose another entry. Clear the marker on decoded audio or playback progress, removal or session replacement. Preserve independent playlists and source files.

#### 1.7.2 Verify Android provider recovery

For [#69](https://github.com/YoungLionOrganization/Music-Player/issues/69), follow [manual acceptance](MANUAL_TESTS.md) with disposable MediaStore and SAF entries. Check unavailable and restored access, duplicate URIs, a failed retry without looping and audible playback after one explicit retry. Record actual providers and permission changes.

### 1.8 Recover interrupted HTTP(S) streams

**Contract / acceptance:** Classify transient/permanent failure, bounded cancelable retry and backoff; preserve user stop and seekability semantics.

**Issue:** [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) — Recover interrupted HTTP(S) streams with bounded reconnection. Reproduce on current source before implementing; the original audit may be stale.

#### 1.8.1 Recover HTTP streams in the host

Keep the occurrence and focus through two delayed retries. Validate truncated range responses, live reconnects, rejected access, exhaustion and cancellation with loopback audio. See [SDK behavior](docs/plugin-sdk.md#playback-state).

#### 1.8.2 Verify device playback across HTTPS interruptions

Follow [physical acceptance](MANUAL_TESTS.md) on trusted endpoints. Confirm audible recovery, focus, cancellation and the distinction between seekable recordings and live playback.

### 1.9 Qualify playback speed

**Contract / acceptance:** Expose supported range only; synchronize both decks and platform position/rate, reject unsupported backend or report effective fallback.

**Issue:** [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) — Add configurable playback speed with safe backend fallback. Reproduce on current source before implementing; the original audit may be stale.

#### 1.9.1 Synchronize recording speed across decks and media controls

Persist the preferred speed, expose the effective rate and limits, and preserve media time through manual and automatic handoffs. Test the [playback API](docs/plugin-sdk.md#playback-speed), settings, MPRIS and HTTP fallback. Record the observed pitch behavior.

#### 1.9.2 Verify Android playback speed on devices

Follow [physical acceptance](MANUAL_TESTS.md) for MediaStore and SAF playback, media controls, focus, speed changes during transitions and a return from live streaming.

## 2.0 Extension lifecycle and host registry

**Priority:** P0. **Ownership / inspection:** src/Plugins.cpp; src/Plugins.h; src/Catalog.cpp; sdk/MusicPlugin.h; MusicPlayerContent/App.qml; plugins.

Bundled, local QML and desktop native contributions use one registry. QML/native code executes with user privileges; no sandbox claim. Host remains usable after failure.

### 2.1 Register disable and remove fixture contributions

**Contract / acceptance:** Exercise registry state after restart; verify removal leaves default shell and active playback intact.

### 2.2 Reject duplicate IDs and unsafe paths

**Contract / acceptance:** Canonical entry beneath owned package root, validated manifest and unique ID; reject invalid package while retaining previous usable manifest.

### 2.3 Persist independent enable/disable state

**Contract / acceptance:** Use stable plugin IDs; deactivate dependent contributions safely, fallback if selected shell/effect removed, allow reactivation without reinstall.

**Issue:** [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) — Add persistent plugin enable and disable lifecycle. Reproduce on current source before implementing; the original audit may be stale.

### 2.4 Resolve dependencies and version constraints

**Contract / acceptance:** Deterministic graph, supported SemVer constraints, missing/cycle/conflict diagnostics and atomic activation; no speculative package manager.

**Issue:** [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) — Resolve plugin dependencies and conflicting version constraints. Reproduce on current source before implementing; the original audit may be stale.

### 2.5 Validate staged runtime initialization

**Contract / acceptance:** Instantiate required properties and verify health/timeout before committing manifest; rollback on runtime failure, preserve current session.

**Issue:** [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) — Validate plugin runtime initialization before committing updates. Reproduce on current source before implementing; the original audit may be stale.

### 2.6 Implement safe native unload and uninstall

**Contract / acceptance:** Track loader and dependent objects, stop contributions and destroy references before unload; restart-required when unsafe, never unload running code.

**Issue:** [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) — Implement safe native plugin uninstall and unload lifecycle. Reproduce on current source before implementing; the original audit may be stale.

### 2.7 Collect unreferenced plugin packages

**Contract / acceptance:** Reference active/installed/previous manifests, lock and clean only managed digest roots; retain rollback and user-owned paths.

**Issue:** [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) — Garbage-collect unreferenced installed plugin packages. Reproduce on current source before implementing; the original audit may be stale.

### 2.8 Define least-privilege trust model

**Contract / acceptance:** Separate bundled, trusted executable and data-only presets; explicit capabilities and consent; enforce where possible, disclose in-process limits.

**Issue:** [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) — Define least-privilege plugin permission and trust model. Reproduce on current source before implementing; the original audit may be stale.

### 2.9 Evaluate crash-isolated extension host

**Contract / acceptance:** Only for compatible contribution types, versioned bounded IPC and restart budget; no arbitrary execution access, host audio survives worker failure; preserve existing trusted path.

**Issue:** [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) — Isolate third-party plugin crashes from the main application. Reproduce on current source before implementing; the original audit may be stale.

### 2.10 Qualify safe mode

**Contract / acceptance:** Start bundled contributions only with --safe-mode, recover from corrupt registry/preferences and persist explicit recovery choices.

## 3.0 Android controls and media session

**Priority:** P0. **Ownership / inspection:** src/AndroidMediaSession.cpp; src/AndroidAudioOpen.cpp; integrations/android/src/xyz/younglion/musicplayer/PlaybackService.java; integrations/android/src/xyz/younglion/musicplayer/MusicPlayerActivity.java; docs/android-device-profiling.md.

Android media session controls the same Qt engine; foreground service is lifecycle/control integration, not an independent decoder. Force-stop must stop playback.

### 3.1 Compare provider metadata and system controls

**MP-02 implementation.** The Android session publishes artist, album and a maximum 256 px cover from the current deck. One worker coalesces metadata changes. C++ and Java check the entry generation before publishing. The stored display title is available after a cold start.

**Contract / acceptance:** Real phone/tablet test of content URI title, artist, artwork, duration and lock screen/notification transport, matching active entry.

### 3.2 Cancel scan while audio decodes

**Contract / acceptance:** SAF/MediaStore import cancellation cannot stall queue or audio; measure actual playback and report blocked provider query limitations.

### 3.3 Recover transient audio focus

**Contract / acceptance:** Test loss/transient/duck/gain, resume only if policy and prior user intent allow, no unwanted playback after manual pause.

**Issue:** [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — Recover Android playback after transient audio focus loss. Reproduce on current source before implementing; the original audit may be stale.

### 3.4 Pause when external route disconnects

**Contract / acceptance:** Test ACTION_AUDIO_BECOMING_NOISY, wired/Bluetooth disconnect and both decks; preserve explicit pause; no unexpected speaker playback.

**Issue:** [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — Pause Android playback when headphones or external audio routes disconnect. Reproduce on current source before implementing; the original audit may be stale.

### 3.5 Handle foreground service start failures

**Contract / acceptance:** Test permission/restriction/exception paths, reconcile notification/session state and surface actionable error, no invisible uncontrolled background playback.

**Issue:** [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — Handle Android foreground playback service startup failures. Reproduce on current source before implementing; the original audit may be stale.

### 3.6 Recover persisted URI grants

**MP-02 implementation.** Persistable grant requests share one bounded worker. Duplicate outstanding keys coalesce. Document providers can limit retained grants independently. See 6.7 for error recovery.

**Contract / acceptance:** Detect revoked/inaccessible URI, offer reselect/relink, preserve playlist identity and report permission denial without retry loop.

**Issue:** [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — Recover persisted Android content URI permissions. Reproduce on current source before implementing; the original audit may be stale.

### 3.7 Qualify media-session timing

**Contract / acceptance:** Batch redundant updates, publish immediate material state/seek changes and correct extrapolated position; no stale callbacks across source change.

### 3.8 Qualify Android lifecycle

**Contract / acceptance:** Rotate, background, Home/lock, notification/headset commands, process death and relaunch; distinguish durable state restoration from seamless playback.

### 3.9 Validate Android launcher icon

**Contract / acceptance:** Check adaptive foreground/background, round, monochrome and legacy resources on actual launcher/TV; verify installed APK icon, not just source XML.

### 3.10 Qualify storage and runtime permissions

**Contract / acceptance:** Android 13+ audio permission and legacy access, user-denied fallback to picker; no blanket storage permission or access to other apps' private data.

## 4.0 Audio routing, transitions and signal integrity

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/Player.h; src/TrackTransition.h; tests/track-transition.cpp; tests/player-queue.cpp.

Both decks must follow one routing and master-gain policy. Fade/crossfade/mix are not gapless; no promise of sample-continuity from two QMediaPlayer instances.

### 4.1 Verify output-device switching and hot plug

**Contract / acceptance:** The desktop selector uses session-local device IDs, applies one route to both decks and returns to system default after disappearance. Android follows system routing. Observe QMediaDevices audioOutputsChanged and reproduce Linux PipeWire/PulseAudio system default change during active and overlapping playback, disconnect and fallback; explicit device preference only with tested semantics.

**Issue:** [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — Manage audio output devices and hot-plug routing. Reproduce on current source before implementing; the original audit may be stale.

#### 4.1.1 Verify Linux PulseAudio routing

The host updates both decks before emitting `outputsChanged`. Track explicit choices by device ID through list reordering and system default changes. Linux builds with libpulse store a fingerprint of an explicit ID and restore it only if present. Forget it on removal, startup without the device or a return to system routing. Reconnection must preserve pause and the fallback route. Exercise the bundled selector, active and overlapping playback, actual monitor samples at 44.1 and 48 kHz, entry identity, progress and gain on a private server.

#### 4.1.2 Qualify physical and native routing

Repeat active and overlapping switches, unplug, reconnect and suspend with PipeWire, physical Linux outputs, Windows and macOS. Verify mobile system routing, focus and headset loss on hardware. Record actual output, speaker leakage and timing separately from software monitor signals.

### 4.2 Diagnose audible transition artifacts

**Contract / acceptance:** Reproduce reported track-switch crackle using fixed real tones and music, capture output/loopback with consent, compare Off/Fade/Crossfade/Mix, sample rates, buffer discontinuity and route changes; distinguish gain envelope from backend underruns.

### 4.3 Validate gain and headroom envelope

**Contract / acceptance:** Test smooth endpoints, attenuation-before-raise order, master volume/headroom for correlated material, cancel/seek/stop and exact final gains; actual waveform capture required for audible claim.

#### 4.3.1 Bound gain changes when replacing or cancelling transitions

[Issue #89](https://github.com/YoungLionOrganization/Music-Player/issues/89) covers interrupted blends. Verify the envelope endpoints and the sum of both gains after each output write. During playback, a replacement starts from the surviving gain. On cancellation, retire the other output and increase the surviving gain by at most one tenth of the current master per timer tick, subject to output precision. Repeated volume commands must preserve the ramp. Apply reductions and mute immediately. Verify final gains, entry identity and progress with decoded audio. Never wait for gain recovery to pause, stop or suspend on focus loss.

#### 4.3.2 Measure interrupted transitions on hardware

Repeat #89 with physical device output capture. Compare rapid navigation, seek, pause, disabling effects and volume changes with uninterrupted transitions. Record sample discontinuities, clipping and underruns independently of the control values and software monitor. Keep the broader listening matrix in 4.2 open until separately verified.

### 4.4 Implement compatible true gapless playback

**MP-02 implementation.** The Qt 6.8 QMediaPlayer API in this application has no next-source sample scheduling or reliable encoder padding contract. The two decks have independent output clocks. The analysis tap runs after decode and cannot splice the rendered stream. No selected backend exposes a verified sample-exact mode through this interface. With overlap off, use ordinary end-of-media advancement. With overlap on, retain the local dual-deck transition and single-source fallback. A shared PCM sink would need a separate timing, focus, routing and codec qualification before advertising seamless output.

**Contract / acceptance:** Evaluate native gapless support or shared PCM pipeline for compatible local tracks, encoder delay/padding and exact sample boundary; retain fallback and distinguish crossfade.

**Issue:** [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — Implement true gapless playback for compatible local tracks. Reproduce on current source before implementing; the original audit may be stale.

### 4.5 Guard dual-deck state transitions

**Contract / acceptance:** Bind prepare/start/end/error callbacks to deck and generation, cancel safely on seek/manual next/route change; no stale audio or double advance.

#### 4.5.1 Protect playback from unusable local preloads

For [#87](https://github.com/YoungLionOrganization/Music-Player/issues/87), compare Off, Fade, Crossfade and Mix with a missing, corrupt, unreadable or video-only next file. A failed automatic preparation leaves the outgoing occurrence playing at its original gain until natural end. Video progress alone cannot activate a local deck. Audio with embedded artwork remains eligible. A manual skip may leave the outgoing track early. In both cases stop on the failed occurrence once, mark it for retry and let the user retry or move on.

#### 4.5.2 Guard delayed deck callbacks

Exercise slow loads, late start and end signals and delayed decoder errors across seek, manual navigation, route changes and deck reuse. Check deck identity and generation before handling deferred work. Verify no stale output, repeated preparation or double advance. Qualify Android provider delays and physical output separately.

##### 4.5.2.1 Honor transport commands during deferred handoff failure

A failed preparation can notify controllers before direct fallback. Keep the outgoing selection intact while retiring the failed deck. If a controller pauses, stops, clears the queue, seeks or selects a different entry during notification, the old failure must not restart playback or replace that decision. Resolve any surviving destination by occurrence ID. Verify the selected entry, generation, position and playback intent in Fade, Crossfade and Mix.

##### 4.5.2.2 Qualify delayed starts, ends and route changes

Exercise delayed starts, natural end, decoder errors and route changes while reusing a deck. Include slow provider loads and physical Android checks. Verify that retired callbacks cannot take over playback or cause a second advance.

###### 4.5.2.2.1 Preserve navigation at early overlap end

An incoming recording can finish before the transition timer, for example after a speed increase. The natural end may advance the queue once if the same deck and generation still own playback after controllers receive the transition notification. Preserve Pause and any newer selection, even when two occurrences share a URL. Verify progress in Fade, Crossfade and Mix.

###### 4.5.2.2.2 Verify delayed callbacks across deck reuse and routing

Exercise late starts, end notifications and errors after a deck has been reassigned or the route has changed. Include slow providers and physical Android output. Verify that only the current occurrence controls progress and output.

###### 4.5.2.2.3 Replace a pending manual transition safely

A second skip can retire the pending preparation before reusing its deck. Retirement notifies controllers synchronously. Honor a pause, stop, seek or newer selection made during notification, including a pause followed by immediate resume. Follow a moved destination by occurrence ID, abandon a removed destination and handle an empty queue. Verify ordinary rapid Next and duplicate recordings in Fade, Crossfade and Mix.

###### 4.5.2.2.4 Preserve replay at early overlap end

An incoming track can end while its transition is still active. A controller that reselects that occurrence, resumes after Pause or seeks during retirement keeps the same deck and generation. Retire the old playback deadline before notifying controllers. Verify that playback progresses from the requested position and that an unopposed end still advances once in Fade, Crossfade and Mix.

###### 4.5.2.2.5 Preserve the outgoing selection after a failed skip

When a failed preparation closes, a controller can select the still-playing entry again during either the transition or state notification. This command supersedes direct fallback even though the active deck, entry generation and failed destination remain unchanged. Check both Next and selection of a nonadjacent entry in Fade, Crossfade and Mix. Without a new command, preserve the failure behavior in 4.5.1.

###### 4.5.2.2.6 Follow a moved entry after a failed manual skip

When a controller edits the queue as a failed preparation closes, keep the manual destination by occurrence ID until notifications finish. A move must not let an automatic preload take its place, even near the end of the outgoing track. Verify that direct fallback selects the moved occurrence once among duplicate URLs. Removing it cancels the skip. Newer transport commands still take precedence.

### 4.6 Qualify automatic/manual transition settings

**Contract / acceptance:** Persist duration/mode/auto/manual separately, handle short tracks and streams, stop inactive deck, no silent change to musical output.

#### 4.6.1 Recheck automatic transitions after queue edits

For [#91](https://github.com/YoungLionOrganization/Music-Player/issues/91), compare local append, move and removal before and inside the automatic window in Fade, Crossfade and Mix. Preserve a surviving active occurrence and its decoder position. Prepare the eligible successor while at least 250 ms of playback time remain. A failed attempt belongs to a queue occurrence, even when URLs repeat. Unrelated edits must not retry that failure. Replacing the successor can start a new attempt. Advance once, switch directly below the threshold and respect explicit transport decisions.

#### 4.6.2 Qualify independent transition preferences and fallback

Verify separate mode, duration, automatic and manual preferences across restarts and changes during playback. Cover short recordings, streams, inactive deck shutdown and direct fallback. Keep the physical Android provider checks in [#77](https://github.com/YoungLionOrganization/Music-Player/issues/77) separate from desktop results.

##### 4.6.2.1 Keep desktop transition preferences independent

Restore mode, duration and both switches independently. A pending Fade or an overlap belongs to the command that started it, even after the incoming deck becomes active. Changing the other switch must preserve both gains, playback position and the intended handoff. Disabling the matching switch cancels the effect. Verify one advance and an inactive deck that is stopped, unloaded and silent. Check direct changes with the corresponding switch off, automatic advance from recordings shorter than one second and transitions to and from HTTP streams.

##### 4.6.2.2 Qualify Android provider transitions

The player accepts file and content schemes for transition preparation. On physical Android devices, verify duration and seekability for both MediaStore and SAF entries. Observe automatic and manual handoffs, deck changes, output and focus. Record direct fallback separately for unsupported providers. The [MP-01 reference APK procedure](MANUAL_TESTS.md#6-local-transitions-interrupted-fades-and-failures) describes the older file-only behavior.

### 4.7 Validate volume and device recovery

**Contract / acceptance:** Master gain applies to both decks, mute/volume persist, route loss yields safe paused/recovered state; user-selected output and system-follow behavior documented.

#### 4.7.1 Persist mute and restore master volume

Keep one master level in Player. Zero silences both decks during automatic and manual transitions without interrupting transport. Repeated zeros from media controls or the shell preserve the last positive level across route changes and queue checkpoints. Restore a muted session without autoplay. Verify that Unmute restores the saved level in compact and wide layouts, with 0.7 as the fallback for missing or invalid values.

#### 4.7.2 Verify volume recovery on physical devices

On the native routes in 4.1.2, test selected and system outputs during route loss, suspension and recovery. Record both decks, output signal, Android audio focus and playback state. Verify that recovery respects mute and pause and that explicit unmute restores the selected level.

### 4.8 Establish audio quality regression

**Contract / acceptance:** Use deterministic PCM fixtures and physical/listening tests for clicks, clipping, underruns, latency and channel integrity; no hidden DSP, volume normalization or resampling claims.

#### 4.8.1 Verify steady stereo output on Linux

Generate a different tone for each channel and recording. Sample the selected private PulseAudio monitor at 44.1 and 48 kHz during steady playback after startup, automatic advance and manual return. Verify channel identity, signal level, peak and longest continuous zero run in a fixed window. Test the detector with known faults. Preserve the routing checks in 4.1.1.

#### 4.8.2 Qualify transition boundaries and physical output

Measure clicks, clipping, gaps, underruns, latency and channel separation across actual boundaries. Compare decoded samples, backend events and consented hardware captures. Record listening results separately. Investigate the zero runs from MP-33 under 4.2.

## 5.0 Queue identity, shuffle and transport

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/TrackListModel.h; src/Mpris.cpp; tests/player-queue.cpp; docs/playlists.md.

Queue is a mutable playback snapshot independent of library and saved playlist. Stable entry IDs distinguish duplicate URLs; structural edits preserve active identity.

### 5.1 Use a stable shuffle bag

**Contract / acceptance:** Each eligible entry once per cycle, handle duplicates and insert/remove/reorder, repeat modes, exhaustion and explicit reset; deterministic seeded fixtures.

**Issue:** [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — Shuffle playback: play each eligible queue entry once per cycle. Reproduce on current source before implementing; the original audit may be stale.

The C++ session gives each occurrence a monotonic ID. ShuffleOrder previews without consuming speculative loads. The committed selection updates a randomized bag and a 1,024-entry history cursor. Linked group changes follow the identity rules in 5.3. When the active ID disappears, Player selects from surviving forward history and then the remaining bag. Repeat all wraps relative to the last surviving selection. Appending a turn before an automatic wrap cancels that preload. Controls use the same capability queries. See [queue semantics](docs/playlists.md).

### 5.2 Track actual shuffle playback history

**Contract / acceptance:** Bound visited entry IDs and cursor; Previous respects actual sequence and restart-current threshold; reconcile deleted entries.

**Issue:** [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — Shuffle playback: make Previous follow actual playback history. ShuffleOrder coalesces adjacent visits to the same ID after deletion and preserves the next surviving visit if the active entry disappears. Player commits a manual transition at handoff. Until then Next can reverse a pending Previous. See [navigation](docs/playlists.md#shuffle-and-navigation).

### 5.3 Define stable queue-entry identity

**Contract / acceptance:** Unique ID per occurrence, survive move, duplicate URI and group operations; do not confuse row index with identity. Player assigns a fresh session ID to each queue occurrence. After a committed playlist move or removal, it applies the same edit to each linked group’s IDs if the edited URLs match the saved list. Full snapshots and mismatches use per-group URL occurrence order. The active ID determines the new row.

### 5.4 Qualify grouped queue operations

**Contract / acceptance:** Move/remove/unlink groups and tracks, stable current item and group linkage, no partial invalid mutation; preserve linked playlist semantics. QueueTrackModel publishes group boundaries with the corresponding rows. The bundled shell clears the selected menu row when the queue changes. Removing a later track refreshes navigation even if the current index stays the same.

### 5.5 Validate clear queue contract

**Contract / acceptance:** Stop playback, cancel transitions, clear selection and persist empty queue; never modify library or saved lists. Player clears all groups, including empty links, and synchronizes the empty snapshot even if restore filtered out every row. Pause without a selection leaves transport stopped.

### 5.6 Qualify repeat, next, previous and seek

**Contract / acceptance:** One owner for automatic end and user navigation; repeat off/all/one, empty/single/duplicate queue and unseekable stream. Player retires an automatic wrap when a new occurrence joins the current cycle. Explicit skips retain their destination. Previous waits for a pending return to row zero or a shuffle history visit to commit. Next can reverse that return. Verify Android media controls separately under 3.7.

### 5.7 Avoid large queue construction stalls

**Contract / acceptance:** Lazy labels, indexed lookup and bounded background construction/persistence; measure 10k+ rows; preserve plugin snapshots on explicit request.

#### 5.7.1 Index queue groups and load visible labels on demand

Use indexed membership for track actions. The bundled queue and group manager must read individual groups without building complete snapshots. Preserve empty links, duplicate occurrences and explicit plugin snapshots. Measure at least 10,000 grouped rows.

#### 5.7.2 Bound large queue construction

Prepare large selections off the GUI thread with bounded work and cancellation. Index occurrence and URL lookups. Measure responsiveness, memory and playback while building and applying 10,000 or more rows. The host accepts one multi-file picker job at a time. A worker prepares URLs, occurrence IDs and first-match indexes. The GUI thread discards cancelled work, retries against changed rows or publishes once using the current transport and shuffle state. Clearing or replacing the queue cancels the pending selection.

#### 5.7.3 Bound large queue persistence

Coalesce superseded writes and bound background work. Preserve the latest queue and selection on shutdown. Measure event delays and storage cost for at least 10,000 rows. Coordinate with 5.8 for recovery. At 256 tracks or groups, batch automatic checkpoints for 25 ms and serialize one shared snapshot at a time on a dedicated worker. Keep later edits in the player until the next write. Explicit save, clear, suspension and shutdown drain earlier work before committing the latest state.

### 5.8 Persist queue and recover interrupted writes

**Contract / acceptance:** Versioned durable state and migration, safe empty/corrupt restore, no credential persistence; no unexpected autoplay. Version 1 keeps ordered URLs, groups, selection and offset together in one QSettings value. Read legacy keys only if that value is absent. Reject malformed or unsupported checkpoints. Omit entries with user information, queries or fragments from both the checkpoint and compatibility keys. Verify interrupted atomic sync on a file backend and restart in a separate process.

## 6.0 Library import, provenance and reconciliation

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/LibrarySources.h; src/AndroidAudioOpen.cpp; integrations/android/src/xyz/younglion/musicplayer/AudioDocuments.java; tests/player-queue.cpp; docs/library-performance.md.

Library is persistent additive collection with source membership; unavailable is not deleted. Background import owns database connection; never remove user audio.

### 6.1 Qualify background database writes

**Contract / acceptance:** Current docs describe worker-owned SQLite connection and batched imports; verify no GUI-thread bulk write/refresh bottleneck, cancellation and shutdown while playing.

**Issue:** [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — Move bulk SQLite library writes off the GUI thread. Reproduce on current source before implementing; the original audit may be stale.

### 6.1.1 Decouple transport from metadata persistence

Coalesce duration and decoder tags into one lightweight worker write plus one pending refresh. Use a separate SQLite connection and report write failure without logging private paths. Test Play, Pause and Next under a held write lock. Preserve provider metadata and omit artwork from the queue. Local folder repeats validate source membership, size and modification time before writing. See [benchmarks](docs/library-performance.md).

### 6.2 Detect missing and moved tracks

**Contract / acceptance:** Use source provenance and local fingerprints; only provably missing source members removed, preserve manual pins and playlist references; relink explicitly.

**Issue:** [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — Detect missing and moved library files and support relinking. Reproduce on current source before implementing; the original audit may be stale.

### 6.3 Monitor registered roots incrementally

**MP-02 implementation.** The user may subscribe to one desktop root. Watch at most 256 directories, debounce bursts for 350 ms and reconcile changed subtrees only against the registered source. Preserve membership outside the subtree and on cancelled or inaccessible scans.

**Contract / acceptance:** Persist authorized local roots and debounce changes; bounded watcher/poll fallback where needed, inaccessible subtree retained, no recursive polling by default.

**Issue:** [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — Monitor registered music folders for incremental changes. Reproduce on current source before implementing; the original audit may be stale.

### 6.4 Validate cancellation and progress

**Contract / acceptance:** Current pipeline has discovered/processed and precommit cancellation; test no partial commit, provider delay, stale callback and UI cancel state.

**Issue:** [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — Add cancellable library scans and meaningful progress. Reproduce on current source before implementing; the original audit may be stale.

### 6.5 Qualify filesystem source reconciliation

**Contract / acceptance:** Local folder recursion, symlink rules, case/platform identity and changed/missing files; legacy imports pinned; source overlap never deletes other membership.

### 6.6 Qualify MediaStore and SAF import

**MP-02 implementation.** Explicit Android content opens consult resolver MIME and display name on a bounded serial worker. The same audio type and extension rules apply to tree scans. Only audio/* and application/ogg are advertised for VIEW.

**Contract / acceptance:** Use worker query by volume and explicit SAF roots, permission denial fallback, nested SD-card folders, indexed vs hidden files; no claim of all-device scan.

### 6.7 Improve cross-provider deduplication

**MP-02 implementation.** SQLite retains the original logical URL and verified URI alternatives by exact provider identity. Decoder failure queues another untried alternative after unwinding the signal. A generation and source guard prevents a late retry from changing another selection.

**Contract / acceptance:** Exact official MediaStore identity only where available; avoid fuzzy title/filename dedup, migrate existing duplicates with review, retain permission failover.

### 6.8 Preserve import isolation

**Contract / acceptance:** One bounded import transaction, queue remains responsive, generation-aware progress/error/cancel; no automatic queue append.

### 6.9 Document existing import architecture

**Contract / acceptance:** Library performance and device profiling docs describe worker-owned connection, provenance, cancellation and MediaStore route.

**Baseline evidence only:** docs/library-performance.md; docs/android-device-profiling.md. No fresh execution is asserted.

## 7.0 Metadata, artwork and scalable storage

**Priority:** P0. **Ownership / inspection:** src/TrackMetadata.h; src/ArtworkCache.h; src/LibrarySearch.h; src/TrackListModel.h; src/Player.cpp; tests/player-queue.cpp.

Versioned SQLite metadata, bounded extraction and caches. Missing metadata uses truthful filename fallback; art and title enrichment do not alter playback.

### 7.1 Complete rich background metadata

**Contract / acceptance:** Current title/artist/album/duration and local fingerprint exist; validate tags and embedded covers, genre where supported, provider revision and no decode-all on GUI. Extend with the versioned field, embedded/tag/sidecar and migration requirements in 24.1–24.4; do not infer vendor metadata availability.

**Issue:** [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — Extract and persist rich music library metadata. Reproduce on current source before implementing; the original audit may be stale.

### 7.2 Qualify paged library model

**MP-02 implementation.** Tracks search uses title. Artist and album views page through cached summaries. Browsing requests neither decoding nor rich fields. The platform Find shortcut targets the library filter.

**Contract / acceptance:** Current 128-row pages and 16-page cache in docs; test 100k synthetic rows, stable selection/search/order, deep offset/count latency and no unbounded built-in snapshots.

**Issue:** [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — Replace full library snapshots with a scalable paged model. Reproduce on current source before implementing; the original audit may be stale.

### 7.3 Surface SQLite initialization errors

**Contract / acceptance:** Check directory, open, PRAGMA/schema/migration and query failures; explicit unavailable/retry state and preserve existing database.

**Issue:** [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — Surface SQLite initialization and schema failures. Reproduce on current source before implementing; the original audit may be stale.

### 7.4 Validate artwork cache budget

**Contract / acceptance:** 384px, 32 MiB/512-file target from ArtworkCache; atomic JPEG, corrupt/oversized image handling, local revision key and provider invalidation; true read-based LRU if justified. Detailed art and shareable assets use separate bounded ownership in 24.5 and 24.10; retain current thumbnail contract. The on-disk thumbnail budget is not permission to retain rich decoded images in RAM; final consumer release in 24.13 is mandatory.

### 7.5 Qualify background metadata index

**Contract / acceptance:** One asynchronous media load at a time, keyset iteration, skip unchanged local fingerprints and cancel safely; no playback deck interference. 24.13 is binding: no automatic rich-tag startup/full-library sweep; explicit bounded indexing only, with no retained per-track detail payloads.

### 7.6 Optimize index/search startup

**Contract / acceptance:** FTS5 trigram optional, literal input only, indexed query and asynchronous initial build/count if measured; test Unicode fallback and missing FTS support.

### 7.7 Retain reliable tags across sources

**Contract / acceptance:** Partial metadata cannot erase nonempty tags or official provider fingerprints; preserve Studio titles, distinguish unknown from empty. Use field-specific precedence/provenance and revision rules (24.4); local user overlays survive remote/source changes.

### 7.8 Qualify storage durability and ownership

**Contract / acceptance:** Separate worker connections, WAL/transaction, bounded retries, schema version and backup/migration; check corrupt/disk-full/locked DB and concurrent launch.

### 7.9 Document source-level cache limits

**Contract / acceptance:** ArtworkCache declares 32 MiB, 512 entries, 384 edge; runtime adherence not certified.

**Baseline evidence only:** src/ArtworkCache.h. No fresh execution is asserted.

## 8.0 Playlists and durable user data

**Priority:** P0. **Ownership / inspection:** src/PlaylistStore.h; src/Player.cpp; src/TrackListModel.h; docs/playlists.md; tests/player-queue.cpp.

Saved lists independent of active queue; stable list and ordered-entry identity, duplicates and empty lists intentional. Deleting a playlist never deletes audio.

### 8.1 Qualify transactional playlist migration

**Contract / acceptance:** PlaylistStore already imports QSettings into SQLite; verify empty lists, duplicates, rollback, reopen and original settings backup; disclose downgrade limitation.

**Issue:** [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — Migrate saved playlists from QSettings to transactional storage. Reproduce on current source before implementing; the original audit may be stale.

### 8.2 Qualify playlist CRUD and ordering

**Contract / acceptance:** Create/rename/delete/append/remove/reorder with stable IDs and counts, atomic edits, collision handling and explicit deletion confirmation.

### 8.3 Preserve active queue snapshot

**Contract / acceptance:** Manual playlist edits do not unexpectedly mutate active playback; linked group behavior explicit; test active item and duplicate entries.

### 8.4 Qualify folder playlist creation

**Contract / acceptance:** Background bounded scan, deterministic order, cancellation and name collisions; folder playlist is snapshot not watched root unless explicitly designed.

### 8.5 Validate M3U/M3U8/PLS import and export

**Contract / acceptance:** 8 MiB/100k limits per docs, relative paths, UTF-8 and ordered duplicates; HLS remains stream; unsupported schemes rejected, no hidden network fetch.

### 8.6 Qualify Android playlist provider access

**Contract / acceptance:** Verify supported content URI read/write and folder selection on device, persist grants only with consent; unsupported paths clearly reported.

### 8.7 Recover user state and backups

**Contract / acceptance:** Transactional import/edit/export, preserve old lists on failure, backup/restore instructions and no deletion of media; test downgrade and multi-instance behavior.

## 9.0 Resonance Studio integration

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/LibrarySources.h; docs/resonance-integration.md; tests/player-queue.cpp.

Independent apps share a read-only local completed history contract. No Studio process, model, server, copy or compulsory dependency. Library additive; smart playlist represents current valid manifest membership.

### 9.1 Document current local integration

**Contract / acceptance:** Integration docs describe QSaveFile completion, QFileSystemWatcher and 180 ms debounce, explicit override and no repeating timer.

**Baseline evidence only:** docs/resonance-integration.md. No fresh execution is asserted.

### 9.2 Qualify discovery across OS and package layouts

**Contract / acceptance:** Native Qt data sibling and historical names, custom path then environment then automatic, multiple manifests and empty/invalid entries; Windows/macOS real verification.

### 9.3 Validate completed manifest import

**Contract / acceptance:** Bound JSON and paths, only readable supported local audio from completed records, preserve Studio title; no incomplete output or arbitrary URL execution. Read the compatible optional published track projection only (24.7), not raw private Studio project or lyric inputs.

### 9.4 Qualify watcher and import coalescing

**MP-02 implementation.** In addition to the history watch, observe up to 64 distinct existing external output directories named by completed records. Recheck after registration to catch concurrent publication. Rebuild smart membership from valid history, preserving the separate user queue and ordinary playlists.

**Contract / acceptance:** Atomic file replacement re-arms watch, nearest parent discovery, concurrent import deferred, activation/explicit refresh and no polling loop.

### 9.5 Preserve smart playlist identity and membership

**Contract / acceptance:** Separate ordered snapshot from additive library; Studio changes update smart membership and linked queue only according to documented behavior; no destructive sync.

### 9.6 Prevent duplicate audio and metadata loss

**Contract / acceptance:** Canonical identity across manual and Studio import; preserve title, no copying or automatic append; playing library track adds/selects one item only.

### 9.7 Qualify Flatpak and Snap shared access

**Contract / acceptance:** Read-only manifest plus actual audio path permission; explicit user shared directory and honest sandbox diagnostics, no confinement bypass.

### 9.8 Design optional mobile export bridge

**Contract / acceptance:** Android/iOS app-private storage cannot be read automatically; user-approved provider/export contract only, no mobile compatibility claim.

## 10.0 Decoded audio analysis pipeline

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/LiveAnalysis.h; src/WaveformScope.h; tests/live-analysis.cpp; tests/waveform-scope.cpp.

Analysis consumes decoded PCM, not fake motion or post-volume loudness. Playback must remain independent of optional analysis. Source/seek/format generations reset signal state.

### 10.1 Move analysis into bounded worker

**Contract / acceptance:** Explicit PCM ownership, bounded queue and drop/coalesce visual frames, generation IDs, no audio thread block, GUI publication cadence; prove playback unchanged.

**Issue:** [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — Move decoded audio analysis into a dedicated worker. Reproduce on current source before implementing; the original audit may be stale.

### 10.2 Suspend unused analysis

**Contract / acceptance:** Current visualizationActive and low-power route exist; count consumers including plugins, hidden/minimized/background/paused state, stop unused base/extra FFT safely.

**Issue:** [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — Suspend unnecessary audio analysis when visualizers are inactive. Reproduce on current source before implementing; the original audit may be stale.

### 10.3 Reuse per-buffer allocations

**MP-02 implementation.** Reuse PCM conversion scratch across active callbacks and clear it when inactive. Display publication backs off after three expensive frames and recovers after thirty cheap frames. See docs/visualizer-first-ux.md for thresholds. Sampling continues independently of the display cadence.

**Contract / acceptance:** Bound scratch/ring buffers and cached windows, avoid per-buffer QVariant conversions; publish only selected frame, retain legacy API compatibility.

**Issue:** [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — Reduce per-buffer allocations and QVariant conversion in audio analysis. Reproduce on current source before implementing; the original audit may be stale.

### 10.4 Validate waveform and scope mathematics

**Contract / acceptance:** Known PCM, bounded history, min/max/mean buckets, rising trigger, transient preservation, mono downmix and dBFS semantics; reset on source/seek.

### 10.5 Validate spectrum and spectrogram

**Contract / acceptance:** Known tones/sample rates, 4096 Hann FFT/96 log bands where current, bounded history and no invented high-frequency data; no calibrated SPL claim.

### 10.6 Validate stereo and vectorscope

**Contract / acceptance:** Actual L/R pairs, mid/side, mono/silence and undefined correlation handling, bounded points/persistence; no fabricated stereo.

### 10.7 Keep analysis capability contract stable

**Contract / acceptance:** Version normalized waveform/spectrum and typed frame properties, consumer subscription semantics and compatibility for existing visualizer plugins.

### 10.8 Qualify numerical tests with real decode

**Contract / acceptance:** Use deterministic synthetic PCM and actual audio-buffer callbacks, seek/change tracks/format, stale generation rejection and bounded latency.

## 11.0 Visualizer rendering and adaptive resource policy

**Priority:** P1. **Ownership / inspection:** MusicPlayerContent/Visualizer.qml; MusicPlayerContent/NebulaSphere.qml; MusicPlayerContent/AnalysisEffect.qml; MusicPlayerContent/IntegratedEffect.qml; MusicPlayerContent/PlayerShell.qml; tests/live-analysis.cpp.

Six built-in effects and plugin renderers share measured audio. Motion smoothing is presentation only. Keep mobile resource use bounded and static artwork fallback.

### 11.1 Benchmark visualizer performance

**Contract / acceptance:** Each effect with matched real audio, device/Qt/settings, p50/p95 frame time, CPU/RSS/GPU/energy where measured, playback glitches and hidden/low-power comparisons.

**Issue:** [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — Establish repeatable visualizer performance benchmarks. Reproduce on current source before implementing; the original audit may be stale.

### 11.2 Evaluate optional GPU renderer

**Contract / acceptance:** Scene graph/shader prototype only after profiling; capability gate and Canvas fallback, identical measured inputs, no mandatory GPU dependency.

**Issue:** [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — Evaluate and implement an optional GPU visualization renderer. Reproduce on current source before implementing; the original audit may be stale.

### 11.3 Qualify six built-in visualizers

**Contract / acceptance:** Spectrum, Waveform, Orbit, Waterfall, Vectorscope, Nebula Sphere: real input, palette, pause/seek/source change, low-power and reduced-motion behavior.

### 11.4 Qualify visual smoothing and transitions

**Contract / acceptance:** Separate attack/release from raw data; hold/release on gaps, bounded outgoing loader, mark discontinuities, never invent waveform or change audio.

### 11.5 Optimize Nebula geometry and particles

**Contract / acceptance:** Bound mesh detail, reuse geometry, batched draw and no hidden rotation; verify mobile 20 FPS target vs actual cadence.

### 11.6 Verify mobile frame and energy budget

**Contract / acceptance:** Current 30 FPS general/20 scope+nebula target, avoid simultaneous layers and background analysis; measure actual physical phone/TV and desktop separately.

### 11.7 Implement adaptive resource lifetime

**Contract / acceptance:** Lazy-load selected effect, unload inactive layers/scratch/caches, keep bounded reusable data when safe; choose CPU/GPU/detail policy from measurements and preferences.

### 11.8 Qualify low-power mode

**Contract / acceptance:** Unload live effect, show static artwork, suspend optional analysis, preserve playback audio and plugin contract; persist setting and restore effect.

## 12.0 Native media controls and desktop integration

**Priority:** P1. **Ownership / inspection:** src/Mpris.cpp; src/Mpris.h; integrations/linux/plasma; integrations/linux/xyz.younglion.musicplayer.desktop; tests/mpris.sh; src/Player.cpp.

System transport controls reflect same authoritative session. Track IDs represent occurrences; output metadata and time units are accurate.

### 12.1 Use stable unique MPRIS track IDs

**Contract / acceptance:** Duplicate URLs and reorder retain distinct entry IDs; validate TrackList/current metadata mapping and object path stability.

**Issue:** [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — Use unique stable MPRIS IDs for duplicate queue entries. Reproduce on current source before implementing; the original audit may be stale.

### 12.2 Emit MPRIS Seeked correctly

**Contract / acceptance:** Discontinuous position changes emit correct microsecond signal, not periodic updates; validate seeks, track changes and rate semantics.

**Issue:** [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — Emit MPRIS Seeked for discontinuous playback position changes. Reproduce on current source before implementing; the original audit may be stale.

### 12.3 Integrate Windows SMTC

**Contract / acceptance:** Capability-gated native transport and metadata, lifecycle/seek/position updates; no second audio session; physical Windows test.

**Issue:** [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — Integrate Windows System Media Transport Controls. Reproduce on current source before implementing; the original audit may be stale.

### 12.4 Register Linux audio file associations

**Contract / acceptance:** Desktop MIME/open-file action and URL/path argument handling, explicit queue policy, test single/multiple local files and no shell interpretation.

**Issue:** [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — Register Linux audio file associations and open-file handling. Reproduce on current source before implementing; the original audit may be stale.

### 12.5 Qualify Plasma controls

**Contract / acceptance:** Install user-local package, actual panel/desktop placements and MPRIS binding, startup/missing player and DPI, no separate decoder.

### 12.6 Evaluate macOS system media controls

**Contract / acceptance:** Only supported native integration, same session and privacy; actual device qualification before advertising.

### 12.7 Qualify media action consistency

**Contract / acceptance:** Headset, global controls, UI and mini player use same play/pause/seek/next; no duplicate command loops or stale metadata.

## 13.0 Android TV, mobile and device qualification

**Priority:** P1. **Ownership / inspection:** MusicPlayerContent/PlayerShell.qml; MusicPlayerContent/App.qml; integrations/android/AndroidManifest.xml; tools/android-profile.py; docs/android-device-profiling.md; .github/workflows/android-build.yml.

Phone, tablet and TV are distinct targets. Emulator and synthetic key tests are not physical device qualification; direct APK vs store restrictions remain distinct.

### 13.1 Complete TV D-pad focus path

**Contract / acceptance:** All actions reachable with directional/Select/Back, focus vs selection distinct, dialog and fullscreen exit, readable ten-foot layout on actual TV.

**Issue:** [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — Complete Android TV D-pad navigation and focus behavior. Reproduce on current source before implementing; the original audit may be stale.

### 13.2 Qualify touch and rotation

**Contract / acceptance:** Compact/landscape navigation, touch targets, long titles, soft keyboard, provider dialogs, persistent selection and scroll position.

### 13.3 Measure physical Android library scale

**Contract / acceptance:** 400/5k/10k real audio, internal/SD/SAF/MediaStore, same device baseline and candidate, 3+ repetitions with scan time, PSS, CPU/frame stats and audible glitches.

### 13.4 Qualify Android background battery behavior

**Contract / acceptance:** Home/lock for 5+ minutes, notification/headset, focus/route loss, low-power and visualizer inactive; report actual energy only if measured.

### 13.5 Validate supported Android ABI/API matrix

**Contract / acceptance:** Unsigned CI and signed APK install/upgrade on actual supported ARM/TV/phone configurations; launcher icon, permissions, versionCode and codec backend.

### 13.6 Preserve Android profile evidence

**Contract / acceptance:** Use tools/android-profile.py and fixed android-perf root; identify raw sampled PSS/gfxinfo limits, redacted device identifiers, no force-clear user data.

### 13.7 Define store-safe plugin policy

**Contract / acceptance:** Direct APK trusted executable extensions vs store build bundled executable/data-only catalog presets; comply with distribution rules, no store publication without approval.

## 14.0 QML UI, theming and accessibility

**Priority:** P1. **Ownership / inspection:** MusicPlayerContent/PlayerShell.qml; MusicPlayerContent/App.qml; MusicPlayer/Constants.qml; qtquickcontrols2.conf; tests/startup.cmake; docs/visualizer-first-ux.md.

Qt Quick Controls Material and YoungLion tokens, visualizer-first experience, adaptive desktop/mobile/TV layout; controls reflect real state and preserve playback.

### 14.1 Complete runtime localization pipeline

**Contract / acceptance:** Stable qsTr keys, catalogs/build/install, persisted language and fallback, placeholders/plurals/glyphs; do not translate URLs, IDs, titles or protocol.

**Issue:** [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — Implement runtime language selection and complete localization pipeline. Reproduce on current source before implementing; the original audit may be stale.

### 14.2 Automate accessibility and keyboard coverage

**Contract / acceptance:** Tab/focus order, accessible names/state, contrast, reduced motion, keyboard/remote activation, dialogs and touch target fixtures.

**Issue:** [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — Add automated accessibility and keyboard navigation regression coverage. Reproduce on current source before implementing; the original audit may be stale.

### 14.3 Repair track overflow menus

**Contract / acceptance:** Reproduce reported three-dot menu misalignment/clipping in queue/library/playlist delegates; test popup anchor, narrow/wide, scrolling and theme. Offer Track details via the existing overflow menu once 24.8 is implemented, without adding visual clutter or duplicate controls.

### 14.4 Qualify visualizer-first responsive layout

**Contract / acceptance:** 320x440, 390x844, 819/820, 1280x800, 1920x1080; keyboard, mini player, compact navigation, long text and fullscreen.

### 14.5 Qualify complete theme palette

**Contract / acceptance:** Current custom Gold/colors and Light/Dark; proposed System follows OS when implemented, preserve persisted choices and plugin Constants; contrast all control states.

### 14.6 Improve settings organization

**Contract / acceptance:** Playback, visualizers, appearance, output, library, plugins and integration groups, actual enabled state and reset semantics; no nonfunctional controls.

### 14.7 Qualify failure and empty/loading states

**Contract / acceptance:** No library, DB error, unavailable codec/provider, plugin failure, scan cancel and stale callbacks; meaningful recovery without blocking audio.

### 14.8 Preserve UI contract for extensions

**Contract / acceptance:** Required player/plugins properties and token binding, theme/focus/motion and shell fallback; avoid duplicated playback controls or unnecessary QML imports.

## 15.0 Plugin SDK contracts and compatibility

**Priority:** P0. **Ownership / inspection:** sdk/MusicPlugin.h; src/Plugins.cpp; plugins/DefaultAppearance.cpp; plugins/compact/manifest.json; plugins/spectrum; docs/plugin-sdk.md.

Stable reverse-domain contribution IDs and explicit SDK/host/platform compatibility. Preserve additive APIs and existing bundled/local examples.

### 15.1 Define versioned SDK metadata

**Contract / acceptance:** Manifest schema, host API range, contribution kind and SemVer negotiation, reject incompatible before execution, migration for legacy packages.

**Issue:** [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — Define versioned plugin SDK compatibility metadata. Reproduce on current source before implementing; the original audit may be stale.

### 15.2 Validate native ABI compatibility

**Contract / acceptance:** Check architecture, OS, Qt/compiler ABI and host interface before instantiation; same-process risk disclosed, incompatible library never executes.

**Issue:** [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — Validate native plugin binary ABI and platform compatibility. Reproduce on current source before implementing; the original audit may be stale.

### 15.3 Document contribution types

**Contract / acceptance:** Current shell, visualizer, page, source, settings; command/mini-player future design, required properties and minimal capability boundary.

### 15.4 Qualify bundled and local QML examples

**Contract / acceptance:** Static default, compact shell and radial native example, load/restart/recovery and theme; Android/iOS native restrictions explicit.

### 15.5 Define capability and dependency contract

**Contract / acceptance:** Reuse 2.4/2.8 trust/dependency rules; narrow player facade where feasible, no unrestricted filesystem or secrets claim for trusted executable code.

### 15.6 Maintain API compatibility tests

**Contract / acceptance:** Fixtures for old/new schema, invalid IDs, entry types, missing properties, unsupported kind and fallback; test source and packaged runtime.

### 15.7 Publish SDK documentation independently

**Contract / acceptance:** Examples, lifecycle, version matrix and unsupported targets; no automatic plugin marketplace or release publication.

## 16.0 Signed catalog client and package security

**Priority:** P0. **Ownership / inspection:** src/Catalog.cpp; src/Catalog.h; src/Plugins.cpp; docs/catalog.md; docs/plugin-sdk.md.

Signed index authenticity and verified artifact digest are necessary, not proof that executable plugin is safe. Fail closed on stale/untrusted updates; retain known good active manifest.

### 16.1 Prevent replay of stale signed index

**Contract / acceptance:** Authenticated revision/time/freshness policy and persisted highest accepted state, explicit offline cache, reject rollback; no trust-on-signed-only.

**Issue:** [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — Prevent replay of stale signed catalog indexes. Reproduce on current source before implementing; the original audit may be stale.

### 16.2 Prevent unintended version downgrade

**Contract / acceptance:** SemVer comparison and per-plugin installed/highest accepted state, explicit reviewed rollback policy, no automatic downgrade.

**Issue:** [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — Prevent unintended plugin version downgrades. Reproduce on current source before implementing; the original audit may be stale.

### 16.3 Authenticate signing key rotation

**Contract / acceptance:** Trusted old-key or independently approved root transition, versioned key IDs, expiry/revocation and safe recovery; no silent key replacement.

**Issue:** [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — Implement authenticated catalog signing key rotation. Reproduce on current source before implementing; the original audit may be stale.

### 16.4 Detect withdrawn installed plugins

**Contract / acceptance:** Show signed withdrawal reason/status, user-reviewed disable/recovery policy; no silent deletion or arbitrary remote code activation.

**Issue:** [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — Detect withdrawn plugins already installed on client devices. Reproduce on current source before implementing; the original audit may be stale.

### 16.5 Discover updates with controlled installation

**Contract / acceptance:** User-controlled checks, verified compatible version and explicit activation/rollback; never autoexecute untrusted downloads.

**Issue:** [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — Add automatic plugin update discovery and controlled installation. Reproduce on current source before implementing; the original audit may be stale.

### 16.6 Improve catalog detail pages

**Contract / acceptance:** Version, author, license, contribution type, platform/ABI/SDK, permissions, withdrawal and digest; no misleading trust badge.

**Issue:** [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — Add detailed plugin catalog pages and compatibility information. Reproduce on current source before implementing; the original audit may be stale.

### 16.7 Validate download and archive bounds

**Contract / acceptance:** HTTPS except explicit local development, redirect scope, size limits, digest, reject traversal/symlink/duplicate/zip bomb, atomic owned staging.

### 16.8 Qualify catalog client failure recovery

**Contract / acceptance:** Malformed signature/index, offline, interrupted download, wrong digest and failed activation preserve previous manifest and playback; redact tokens.

## 17.0 Catalog server, moderation and operations

**Priority:** P0. **Ownership / inspection:** catalog/models.py; catalog/views.py; catalog/forms.py; catalog/settings.py; catalog/admin.py; catalog/tests.py; catalog/compose.yaml; docs/catalog.md.

Optional self-hosted Django/PostgreSQL service; local player functions without server/account. Server validates authorization and manifests; signing key custody separate from developer uploads.

### 17.1 Align server platform selectors

**Contract / acceptance:** Validate macOS and supported architecture choices consistently with client, reject incompatible/unknown target and migrate existing metadata.

**Issue:** [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — Align catalog server platform targets with macOS client support. Reproduce on current source before implementing; the original audit may be stale.

### 17.2 Enforce upload quotas and rate limits

**Contract / acceptance:** Bound per-developer bytes/count/request rate and archive processing, authenticated owner/moderator access, clear rejection and no unbounded storage.

**Issue:** [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — Apply per-developer upload quotas and request rate limits. Reproduce on current source before implementing; the original audit may be stale.

### 17.3 Unify manifest validation

**Contract / acceptance:** Shared versioned schema or cross-language fixtures, canonical ID/path/kind/version/platform constraints and equivalent rejection, not trusting client checks.

**Issue:** [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — Unify server and client plugin manifest validation. Reproduce on current source before implementing; the original audit may be stale.

### 17.4 Scale signed index generation

**Contract / acceptance:** Bound query/inventory and response size, deterministic canonical serialization and signature, transactional snapshot/cache invalidation on moderation.

**Issue:** [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — Make signed catalog index generation scalable and bounded. Reproduce on current source before implementing; the original audit may be stale.

### 17.5 Test backup and disaster recovery

**Contract / acceptance:** Consistent PostgreSQL + package volume backup, separate encrypted key custody, restore and verify package/index signature; no real credentials in source.

**Issue:** [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — Document and test catalog backup and disaster recovery. Reproduce on current source before implementing; the original audit may be stale.

### 17.6 Add Django/PostgreSQL CI

**Contract / acceptance:** Isolated test DB/container, migration, permissions, uploads, moderation, signature, limits and restore fixtures; no production connection.

**Issue:** [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — Add Django catalog and PostgreSQL integration tests to CI. Reproduce on current source before implementing; the original audit may be stale.

### 17.7 Qualify developer/moderator workflow

**Contract / acceptance:** Signup/auth, own uploads, moderation/published/rejected/withdrawn, audit and access checks; no unauthorized cross-account access.

### 17.8 Document optional deployment boundary

**Contract / acceptance:** TLS proxy, debug off, secrets environment and secure key access; no deployment, DNS or production config change from documentation.

## 18.0 Privacy, integrity and failure recovery

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/Catalog.cpp; src/Plugins.cpp; src/PlaylistStore.h; src/LibrarySources.h; integrations/android; catalog.

Protect local user audio, queue, credentials and plugin trust. No forced account, advertising or telemetry; explicit remote streams/catalog requests only.

### 18.1 Protect stream URL credentials

**Contract / acceptance:** Do not persist plaintext tokens/passwords in queue/history/export/logs; redact query/userinfo, approved secure storage or nonpersistent reference, preserve playable consented sessions.

**Issue:** [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — Protect credentials and tokens in stored stream URLs. Reproduce on current source before implementing; the original audit may be stale.

### 18.2 Validate media and file boundaries

**Contract / acceptance:** Canonical local/provider URL, allowed schemes, bounded playlist/image parsing; never execute input, delete original audio or grant arbitrary access.

### 18.3 Protect local databases and preferences

**Contract / acceptance:** Private storage where supported, transactional writes and safe recovery, user-controlled backup/export; no automatic cloud sync.

### 18.4 Review executable plugin boundary

**Contract / acceptance:** Trusted QML/native same-user access disclosed, safe mode, explicit consent and provenance; no false sandbox guarantee, no unnecessary privileges.

### 18.5 Fault-inject storage and media failures

**Contract / acceptance:** Disk-full, locked/corrupt DB, revoked provider, missing file, network failure and process interruption; preserve prior valid state and visible error.

### 18.6 Keep diagnostic data minimal

**Contract / acceptance:** No private file paths, credentials, listening history or device identifiers in public reports; synthetic fixtures and explicit support export.

### 18.7 Preserve license and third-party obligations

**Contract / acceptance:** Inspect actual repository license, Qt/FFmpeg/dependency and asset notices in staged packages; no relicensing or redistributing unapproved assets.

## 19.0 Performance, scalability and architectural boundaries

**Priority:** P0. **Ownership / inspection:** src/Player.cpp; src/TrackListModel.h; src/LibrarySearch.h; src/ArtworkCache.h; src/LiveAnalysis.h; docs/library-performance.md; tools/android-profile.py.

Lightweight local player, bounded resource usage and no unnecessary service or framework. Separate measurements for startup, I/O, audio and rendering.

### 19.1 Define repeatable end-to-end workload

**Contract / acceptance:** 400/5k/10k real tracks plus 100k synthetic model, cold/warm startup, import/rescan/search/scroll, metadata, transitions and background playback.

### 19.2 Measure UI and audio responsiveness

**Contract / acceptance:** Wall time, GUI frame/event p50/p95, CPU/PSS/RSS, storage I/O, playback underruns/glitches and device/render settings; no extrapolation from empty fixtures.

### 19.3 Bound work queues and thread ownership

**Contract / acceptance:** Database connection per owning thread, immutable snapshots and queued signals, cancellation and generation checks; no unbounded GUI allocations.

### 19.4 Evaluate incremental service extraction

**Contract / acceptance:** Player remains single host facade; extract library/queue/analysis/routing only when measured/testable, no wholesale rewrite or QML business logic.

### 19.5 Optimize cold and warm startup

**Contract / acceptance:** Lazy-load library pages/art/effects, avoid eager plugin/metadata work, profile QML imports and DB indexes; preserve user state.

### 19.6 Define cache and unloading policy

**Contract / acceptance:** Offload heavy I/O/analysis from GUI, unload inactive effect/resources, lazy-load visible metadata/art and combine with bounded cache; automatic policy respects device and user choice.

### 19.7 Verify compatibility snapshots

**Contract / acceptance:** Legacy plugin snapshots remain explicit and documented costs; built-in models incremental, queue construction bounded, no breaking SDK change without version.

### 19.8 Record benchmark evidence

**Contract / acceptance:** Exact revision, device/OS/Qt/backend, corpus/settings and repeat min/median/max, failures and limits; physical audio and CI distinct.

## 20.0 Cross-platform CI and installation qualification

**Priority:** P0. **Ownership / inspection:** CMakeLists.txt; .github/workflows/ci.yml; .github/workflows/platform-build.yml; .github/workflows/android-build.yml; .github/workflows/installation-smoke.yml; tests.

Root runtime C++17 and Qt 6.8 floor (not C++20/23 from other projects), out-of-tree build; Qt Design Studio artifacts separate. Arch/CachyOS primary hands-on, Windows/macOS/Android distinct.

### 20.1 Document actual build baseline

**Contract / acceptance:** CMakeLists.txt declares C++17, Qt 6.8, Quick/Multimedia/Sql/Svg and platform-specific DBus/OpenSSL/LibArchive.

**Baseline evidence only:** CMakeLists.txt. No fresh execution is asserted.

### 20.2 Resolve current Windows x64 CTest failure

**Contract / acceptance:** CI #311 at 04070e30f856 failed Windows x64 CTest; inspect failing test/log and reproduce, fix root cause, keep tests and rerun exact matrix; other jobs succeeded.

### 20.3 Record historical green CI

**Contract / acceptance:** CI #308 passed at 71e38326d3e0c686a73e4a3ce8f3670e6050feda; current #311 failure supersedes blanket green claim.

**Baseline evidence only:** https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822. No fresh execution is asserted.

### 20.4 Qualify unsigned Android PR validation

**Contract / acceptance:** CI currently invokes android validate_only; verify PR triggers, no signing secrets on untrusted PR, actual APK build and result, device tests separate.

**Issue:** [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — Run unsigned Android build validation for pull requests. Reproduce on current source before implementing; the original audit may be stale.

### 20.5 Smoke-test actual installed packages

**Contract / acceptance:** Clean Windows/macOS and Linux target startup, codecs/Qt plugins, SQL, extension example, uninstall/upgrade; exact artifact digest, no build-tree substitution.

**Issue:** [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — Smoke-test installed release packages on clean target systems. Reproduce on current source before implementing; the original audit may be stale.

### 20.6 Qualify desktop platform matrix

**Contract / acceptance:** Linux/Windows/macOS x64/ARM64 configured lanes, CTest, actual media backend/route and QML startup; failures isolated, no disabled tests to green CI.

### 20.7 Qualify Arch/CachyOS workflow

**Contract / acceptance:** Clean build, Qt version/dependencies, MPRIS/reference-tone, system audio routing, large library and package install/upgrade.

### 20.8 Maintain targeted test coverage

**Contract / acceptance:** Queue, transition, waveform, live analysis, theme/startup, MPRIS and fixture/plugin/catalog; independent real device tests and failure cases.

### 20.9 Qualify Android signing-independent tests

**Contract / acceptance:** Unsigned compile/manifest/resource/ABI checks, debug/emulator and physical tests; release keystore stays protected.

## 21.0 Release, packaging and shared distribution

**Priority:** P0. **Ownership / inspection:** releases/release.py; releases/distribute.py; releases/release.json; releases/assets.json; .github/workflows/distribute-release.yml; packaging; docs/releases.md; docs/installation.

v0.3.0 published 2026-12-05. Existing version-specific authorization applies only to that release request; no new tag/publish/store upload or signing change from docs.

### 21.1 Document verified published version

**Contract / acceptance:** GitHub v0.3.0 release exists; release.json version 0.3.0, not authorization for future publication.

**Baseline evidence only:** https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json. No fresh execution is asserted.

### 21.2 Synchronize installation docs with releases

**Contract / acceptance:** Verify actual published tag/assets and each channel availability; replace stale v0.2.0 examples via tested mechanism, do not invent package links.

**Issue:** [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — Synchronize installation documentation with verified published versions. Reproduce on current source before implementing; the original audit may be stale.

### 21.3 Complete authenticated OBS publication

**Contract / acceptance:** Validate target project/package provisioning and scoped source-write permission, source/build status and recovery; no credential or external mutation without approval.

**Issue:** [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — Complete authenticated OBS source publication and build verification. Reproduce on current source before implementing; the original audit may be stale.

### 21.4 Qualify macOS signing/notarization

**Contract / acceptance:** Developer ID, hardened runtime and entitlement review, notarization/staple verification on clean Mac, protect credentials; ad-hoc not production signing.

**Issue:** [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — Add Developer ID signing and macOS notarization support. Reproduce on current source before implementing; the original audit may be stale.

### 21.5 Generate actual release SBOM

**Contract / acceptance:** SPDX/CycloneDX actual staged inventory, versions, license and digest binding; verify transitive runtime and corresponding notices.

**Issue:** [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — Generate release SBOMs and dependency/license inventory. Reproduce on current source before implementing; the original audit may be stale.

### 21.6 Merge multi-app package indexes atomically

**Contract / acceptance:** Shared packages.younglion.xyz repository index merge with lock/conditional write or immutable version pointer, preserve other apps, signing and rollback; test concurrency.

**Issue:** [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — Implement atomic multi-application package repository index merging. Reproduce on current source before implementing; the original audit may be stale.

### 21.7 Validate exact-candidate publication

**Contract / acceptance:** Exact main SHA, successful CI/artifact run, allowlist/checksums/signature, publisher/environment and duplicate/draft recovery; no new request or automatic release.

### 21.8 Qualify Linux channels separately

**Contract / acceptance:** Arch/Pacman, APT, RPM/COPR, PPA, OBS, Alpine, Snap and Flatpak: distinguish build, upload, signing and actual client availability; clean install/upgrade.

### 21.9 Qualify Windows/macOS/Android distribution

**Contract / acceptance:** Portable archives/DMG/APK and optional installers/store channels, actual platform startup and signing; Android keystore continuity and versionCode only authorized.

### 21.10 Optimize package storage and egress

**Contract / acceptance:** Measure R2 quota and repeated binaries/source, immutable dedup and retention with rollback; no removal of published assets without approval.

### 21.11 Verify distribution failure recovery

**Contract / acceptance:** Independent channel status, idempotent retry for exact published release, no overwrite of unrelated app indexes or bypass of signature; report partial success.

## 22.0 Long-term product direction and governance

**Priority:** P2. **Ownership / inspection:** AGENT.md; AGENTS.md; ROADMAP.md; ARCHITECTURE.md; README.md; docs.

Stabilize v0.3.x direction before expanded features. Future versions are proposals, not commitments. Permanent IDs, narrow evidence and atomic commits apply throughout (governance P0).

### 22.1 Maintain stable references and agent workflow

**Contract / acceptance:** Read preamble, leaf, ancestors and prerequisites; automatic ranges/parent checks; report exact evidence and issue status; English Atomic & Incremental Conventional Commits.

### 22.2 Map all open issue findings

**Contract / acceptance:** All 60 open issues get primary brief; reproduce old audit findings against current source, mark partial implementation and do not close on docs.

### 22.3 Preserve existing product constraints

**Contract / acceptance:** AGENT.md owns host/extension/build/SemVer rules; AGENTS.md process and safety, keep both consistent; no forced framework or unrelated behavior change.

### 22.4 Define proposed stabilization scope

**Contract / acceptance:** Audio output, crackles, Android lifecycle/performance, library and Windows CI prioritized; exact next version decided by owner.

### 22.5 Evaluate optional advanced audio features

**Contract / acceptance:** Post-stability gapless, playback speed and optional DSP/equalizer only with quality/latency and backend proof; no implicit alteration to audio.

### 22.6 Evaluate further local ecosystem integration

**Contract / acceptance:** Resonance read-only contract first; optional authorized account-free YoungLion Local Link is specified in 23.0. Other YoungLion tools use approved versioned boundaries; no mandatory accounts or servers.

### 22.7 Define stable release acceptance

**Contract / acceptance:** Cross-platform actual playback, scale, accessibility, SDK/catalog integrity and clean update/rollback; no promised release date.

### 22.8 Keep resource strategies visible

**Contract / acceptance:** Report applicable offloading/unloading/lazy/unloading+lazy/automatic policy, measured benefits vs pending; no model-specific strategy imposed on music player.

## 23.0 YoungLion Local Link discovery, sharing and sync

**Priority:** P1 (security/data-integrity prerequisites are P0 before any listener/transfer). **Ownership / inspection:** src/Player.cpp; src/Player.h; src/PlaylistStore.h; src/LibrarySources.h; MusicPlayerContent/PlayerShell.qml; docs/playlists.md; docs/resonance-integration.md; root CMake and platform integrations. The host creates LinkController at startup. Its worker starts only on opt-in. LinkDiscovery, LinkIdentity, LinkSession, LinkExchange and LinkMedia separate multicast, installation pins, TLS 1.3, playlist transactions and storage. See the [v1 wire contract](docs/local-link.md) and [physical checklist](MANUAL_TESTS.md).

**MP-03 implementation under qualification.** Allow account-free local network discovery, one-time sharing and durable playlist links between Music Players and optionally YoungLion Resonance Studio. The same-device read-only history bridge remains unchanged. Prerequisites: 6/7/8/9 (library and playlist contracts), 18 (privacy/recovery), 19 (bounded workers) and relevant 3/13/14/20 platform gates. Phases: 23.1–23.5 contract/discovery/trust; 23.6 one-time copies; 23.7–23.9 durable subscriptions, reconciliation and authorized audio downloads; 23.10–23.13 Studio/queue/UX/lifecycle; 23.14 interoperability and safety qualification. The first useful release scope includes automatic owner→subscriber sync and explicit automatic missing-audio download per subscription; two-way edit proposals in 23.8 are later and must not delay this scope. Stabilization and existing blockers remain prioritized; no version/release authorization.

The current path has one connected peer per installation. Local Link keeps its own worker connection to playlists.sqlite and attaches library.sqlite. It journals complete bounded snapshots, stages verified PCM and projects only playable entries. Link changes reach the host through queued signals. Copies and mirrored lists use different write policies. The source is a Player selection or the existing Studio smart projection. Direct Studio interoperability, LAN equipment and physical Android behavior remain separate verification targets. No release has been authorized.

### 23.1 Define Local Link scope, identities and capabilities

**Contract / acceptance:** YoungLion Local Link (UI: Local Link / Yerel Bağlantı) is an account-free, opt-in, peer-to-peer feature. A device means one local app installation (stable random installation UUID + persistent cryptographic identity; friendly label independent of hostname/IP), not a user account. Music Player instances are peers; Studio is a completed-audio/playlist publisher and may receive explicitly supported media imports later. Discover and advertise independently, share only selected collections, no compulsory server, sign-in, shared filesystem, cloud, internet, remote playback/control or whole-device network inventory. A compatible third-party/device class may participate only through negotiated protocol capabilities; never claim unsupported platforms. Link-disabled startup performs no network work and ordinary local playback/import continues offline.

**Data flow:** Local DB or completed Studio history → committed collection revision → bounded Local Link service → authenticated peer → staged metadata/media validation → receiving library transaction → playlist/linked queue projection. Discovery, trust, transport, sync journal, media store and UI are separate responsibilities; use existing host/worker ownership rather than a second playback engine.

### 23.2 Implement opt-in LAN discovery and availability

**Contract / acceptance:** Prefer service-scoped mDNS/DNS-SD (proposed service type `_yl-local-link._tcp`) over indiscriminate IP/port sweeps. Advertise only protocol version, ephemeral service instance identifier, chosen display name and minimal capability hints; no track names, paths, persistent secret or listening history in discovery. Support IPv4/IPv6, Ethernet, Wi-Fi and interface changes; deduplicate endpoints without trusting discovery as identity. Allow manual local endpoint/pairing QR when multicast is blocked; do not scan whole subnets, forward ports, use UPnP, relay through cloud, or contact public endpoints. Scope traffic to user-approved LAN interfaces and validated on-link peers; avoid VPN/public/cellular routes by default. Time-limit active scans, age out records, stop advertising/listening immediately on disable or network trust change. Handle AP isolation, guest networks, sleep, IP changes, port collisions and permission/firewall denial with accurate status and manual retry.

### 23.3 Pair peers and enforce scoped access

**Contract / acceptance:** Discovery is untrusted and does not authorize transfers. First contact requires explicit confirmation on both devices, binding their authenticated keys using a reviewed pairing mechanism (e.g. QR with full fingerprint or established authenticated short-code comparison); do not accept an unauthenticated self-signed certificate or invent cryptography. Use encrypted authenticated transport (proposed TLS 1.3 where platform Qt TLS supports it, pinned per-installation identities; fail closed without a supported secure backend). Store keys/trust in platform-appropriate protected storage, not playlist DB or logs. Every action is checked on the receiving and serving side: collection catalog/read, one-time receive, subscription, optional media read/receive and later edit proposals are separate grants per peer and collection. Default deny; trusted does not mean all library access. Expire/rate-limit pairing attempts, reject replay/key mismatch, require re-pairing after key loss, show/revoke trust and stop outstanding transfers on revoke. No anonymous file reads or auto-pairing based on IP/name/LAN membership.

### 23.4 Version the interoperable Local Link protocol

**Contract / acceptance:** This section is the canonical cross-repository contract (Studio mirrors it in its [architecture 23](https://github.com/YoungLionOrganization/Resonance-Studio/blob/main/ARCHITECTURE.md#230-younglion-local-link-studio-publisher)). Before implementation, record negotiated version/capabilities, concrete transport and encoding, explicit size/depth limits, error codes and shared golden fixtures. Proposed minimal v1: encrypted peer session, bounded length-framed UTF-8 JSON control envelopes with version, type, request ID, collection/peer context and result/error; binary chunks for explicitly granted media, not base64 audio inside JSON. Message families: hello/capabilities, pair/authorize, list shared collections, snapshot/revision notice, subscribe/unsubscribe, ack/reconcile, media manifest/request/chunk/status; later edit proposal only if both peers support it. Unknown major version or capability fails safely; optional fields/additive changes are negotiated. Keep protocol identifiers language-neutral, independent of Qt/C++ version and OS; no remote execution or forwarding to plugin catalog, Studio CLI/MCP or inference API. Publish synthetic valid/malformed fixtures usable in both repositories; never require the other application to build or run for standalone tests.

### 23.5 Model portable playlists, track lists and media manifests

**Contract / acceptance:** A shareable collection may be a saved playlist, selected tracks/library list (exported as a collection), or Studio smart collection. Sharing the full library is not implicit. Namespace collection ID by originating installation and stable collection UUID; preserve origin through imports/forwarding, stable entry UUID per occurrence (including duplicate tracks), explicit order, title and optional safe metadata. Use portable media ID with content digest (SHA-256), byte size, supported format and sanitized suggested filename; separate local path/provider URI, credentials, artwork cache and source availability from wire data. Never send raw absolute paths, private URIs or stream secrets; remote streams are excluded in v1 unless a later explicitly safe policy is approved. Stable owner identity, monotonically increasing committed revision, operation/request IDs and bounded snapshot; IDs survive rename and restart. Same content may map to an existing local playable file; track/title similarity alone is not proof. Preserve intentional duplicates at entry level and detect incompatible metadata/digest without destroying the prior playable mapping. Canonical rich optional fields/cover/lyrics and revisions are defined by 24.1 and negotiated via 24.10; no private raw metadata.

### 23.6 Send and receive one-time collection copies

**Contract / acceptance:** From playlist/library selection choose Send via Local Link → paired device → metadata only or include audio → preview/confirmation. Recipient approves item count, estimated bytes, source and destination policy; receive as an independent local copy with provenance and fresh local playlist ID, not a permanent subscription. Repeated retries of the same transfer ID must not duplicate playlist/entries or media; a deliberately new copy is allowed. Resolve existing playable files first, mark unresolved entries missing and offer authorized download; no fake playable rows, automatic playback or queue append. Reject, cancel, offline or disk-full leaves prior data valid; completion means actual committed metadata and verified media (or explicit pending/missing status), not merely sent bytes.

### 23.7 Link playlists with event-driven owner-to-peer updates

**Contract / acceptance:** Link playlist creates a persistent, revocable subscription, distinct from one-time copy, with source collection ID, owner identity, last applied revision and scope. Default owner → subscriber read-only mirror; a playlist owned by either Music Player may be published to any paired recipient. Rename, reorder, additions/removals and empty complete snapshots are changes. Observe successful local playlist/Studio-import commits, compare normalized membership and metadata, coalesce bursts and emit a revision notice only for actual changes. Receiver fetches the authorized newer snapshot (initial v1 can use full bounded snapshots; add deltas only after measured need), validates and atomically applies only newer revisions; sends ack after durable commit. Preserve source provenance and prevent echoes by origin/revision, not arrival order or wall clock. Do not treat a missing/partial Studio manifest, disconnected peer or a failed download as deletion. Explicit owner deletion sends a tombstone; preserve cached audio and offer detach into a local copy. Recipients can unlink/freeze their copy, pause sync or revoke the source. An authorized metadata-only change (24.10) advances the collection revision even if membership and audio digest are unchanged; do not resend the same audio.

### 23.8 Reconcile offline and conflicting revisions safely

**Contract / acceptance:** Persist subscriptions, last applied/acknowledged revisions and bounded pending work in transactional local storage. On startup, resume, network change or peer reconnect, exchange revision summaries and request only missing/newer state; retry with capped backoff and jitter, avoid indefinite polling and duplicate jobs. Interrupted state is staged and replayable; older/duplicated/out-of-order/missing-base updates never overwrite newer data. No clock-based last-writer-wins. Initial v1 mirrors are read-only; editable two-way sharing is a later explicit per-collection permission: one owner serializes revision-checked edit proposals with unique operation ID and expected base revision, persists acknowledgements; detached/offline edits become pending proposals or explicit local copies, divergent edits surface a conflict/compare/resolution UI without silent overwrites. Studio generated smart membership always remains source-owned and read-only. No CRDT/multi-master or peer relay until a demonstrated need and separate design.

### 23.9 Transfer and cache authorized missing audio

**Contract / acceptance:** Subscription policies: metadata only, download missing audio on demand, or automatically download missing audio (explicitly enabled per link with storage/network budget). The last mode implements automatic loading on the other device whenever a new linked track is available. Share only source-authorized readable completed audio, never arbitrary caller-supplied paths. Deduplicate by verified size/digest and existing local identity, hash asynchronously on first grant/change (cache only when safe); request via manifest media ID, stream bounded chunks to managed staging on recipient, allow cancellable/resumable ranges bound to same digest, validate size/hash and supported media before atomic promotion and transactional library registration. Existing audio never overwritten on remote filename collision; invalid paths, traversal, symlinks, malformed media, unexpected sizes and hash mismatch fail closed. Enforce count/byte/concurrency/free-space quotas, redacted progress, network and battery policies. Metadata may be visible with downloading/missing/error state before audio is ready. Source deletion/unlink/revocation never deletes user-owned audio; optional explicit cleanup of unreferenced app-managed copies only. Local same-device Studio read-only history still imports without copying.

### 23.10 Integrate Studio publishing and existing smart playlist

**Contract / acceptance:** [Studio architecture 23](https://github.com/YoungLionOrganization/Resonance-Studio/blob/main/ARCHITECTURE.md#230-younglion-local-link-studio-publisher) implements a compatible publisher; existing same-device integration (9.1–9.8) stays read-only and event-driven. Studio publishes only user-selected successfully completed/exported output after atomic history commit; no model/runtime/project/worker exposure. If Studio is on PC A and Music Player on PC A or phone B, select a Studio collection once and keep subscription: reopening Player or connecting a trusted peer reconciles the latest complete snapshot and transfers authorized missing audio. The same-device watcher can publish its existing Studio smart list to a paired Player if explicitly selected, including when Studio itself has not enabled LAN; require file read permission and dedup direct Studio/share paths using verified origin identity/content, never silently forward third-party shared collections. Keep linked Studio and ordinary user playlists visually distinguishable. No Studio dependency for peers that only use Music Player; no access to Android/iOS private app storage. The published metadata projection and separately granted artwork/lyrics follow 24.7 and 24.10.

### 23.11 Apply remote changes through library and linked queue transaction

**Contract / acceptance:** Reuse `src/PlaylistStore.h`, library provenance/deduplication and host-owned linked queue groups in `src/Player.cpp` / `docs/playlists.md`. New sync metadata and subscriptions are durable separately from local playlists and queue. Validate schema and revision before one worker-owned transactional apply with rollback; preserve additive library, user metadata, ordered duplicates, provider grants and local ownership. Refresh only affected saved/smart playlist and already-linked queue group; unaffected groups, shuffle/transport and active occurrence/decoder position preserved as existing rules permit; cleared or unlinked queues remain cleared/unlinked, removed active occurrence follows existing transport contract. Incoming changes must not start playback or recreate removed groups; missing audio visibly unavailable until registered. Unchanged revision or identical projection must not rewrite DB or emit refresh storms.

### 23.12 Expose Local Link controls and transfer diagnostics

**Contract / acceptance:** QML Settings → Local Link: master off by default, separate visibility/discovery, device name, paired/nearby devices, network/interface policy, pairing approvals/permissions, linked collections, pending/missing/offline/last sync, transfer queue, cancel/retry/revoke/unlink and storage usage. Playlist/Library actions distinguish Send one-time copy, Link updates and optional Download audio. Show explicit approval preview and per-peer grant, no auto-disclosure on opening a device card. Localize EN/TR/AZ and existing languages via catalogs; use current theme tokens (Light/Dark/System), accessible focus/keyboard/touch/TV D-pad, compact/wide states and clear permissions/firewall/network errors. Do not mimic an account login or advertise remote/Internet access; visibility off and receiving disabled must have unambiguous effects.

### 23.13 Bound performance, background lifecycle and platform permissions

**Contract / acceptance:** Separate Local Link controller from QML and decoder, bounded asynchronous sockets, file I/O/hash and DB work; use worker-owned DB connection and marshal model notifications. Leave disabled service dormant, lazy-create on explicit enable, unload discovery/session/cache workers when idle/disabled, release partial buffers, offload all heavy I/O off GUI; automatic resource selection must honor playback priority, network/charging/storage and measured device budgets. Rate-limit bursts, cap message/transfer queues and concurrent chunks; no periodic full-library rescan or retransmit. Desktop Linux/Windows/macOS separately qualify native firewall, IPv4/IPv6 and network-change handling; Android phone/tablet/TV qualify service discovery/multicast/local-network/storage permissions, SAF/MediaStore, foreground/background restrictions and battery. No background work after OS force-stop, no promise of accepting transfers while app suspended; resume on allowed foreground/network event, no always-on service requirement. iOS/other targets only after port and platform qualification; no mandatory additional framework or external daemon.

### 23.14 Qualify end-to-end synchronization, trust and recovery

**Contract / acceptance:** Shared protocol fixture suite and local simulated peers: disabled sockets/traffic, two visible peers, denied/accepted/revoked pairing, rogue advertisement, wrong key, replay, unauthorized collection/media/operation, malformed/oversized frames/paths/chunks, incompatible version, duplicate/reordered revisions, concurrent edits, empty vs partial manifest, interruption/resume/hash failure/disk-full, unlink, restart, queue continuity and no secret logging. Real-device matrix: Linux↔Windows/macOS, desktop↔Android, mobile↔mobile where supported, Studio↔Player direct and same-device watcher→remote Player; router/AP isolation, mixed wired/Wi-Fi, IP change, offline then reconnect, permission denial, background→foreground, transfer of already-owned and missing media. Demonstrate PC playlist edit and Studio completed song reaching a previously linked phone automatically without account/internet; distinguish simulated/actual devices and measure CPU/RAM, bytes, disk, latency, battery and actual audio glitches. No new release/version or checkbox completion until exact-revision evidence. Include rich metadata compatibility, field-level authorization and embedded-tag disclosure checks from 24.12.

## 24.0 Rich track metadata artwork and lyrics

**Priority:** P1 (storage integrity, parser security and sharing privacy are P0 prerequisites). **Ownership / inspection:** src/TrackMetadata.h; src/ArtworkCache.h; src/Player.cpp; src/Player.h; src/TrackListModel.h; src/LibrarySources.h; MusicPlayerContent/PlayerShell.qml; docs/library-performance.md; docs/resonance-integration.md; docs/playlists.md; tests/player-queue.cpp. Any new format adapter, metadata store or detail view is proposed, not existing source.

**Owner request (2026-12-15) — partial implementation, see 24.6 and 24.13.** A consistent, unobtrusive metadata experience for ordinary files, Suno/other exported music, Resonance Studio and YoungLion Local Link. Existing metadata cache (title/artist/album/duration plus source fingerprint), artwork cache and Studio title integration are starting points, not proof of rich-field or lyrics support. Music Player owns the interoperable public metadata contract; Studio publishes a compatible projection. Local-first standalone behavior without internet/account/vendor scraping; original audio and private metadata remain protected. Prerequisites: 6/7/8/9 (identity/cache/library), 14 (UI), 18/19 (security/performance); build local model/extraction/lyrics/details (24.1–24.9, 24.11) with mandatory demand-only lifetime 24.13 from the first implementation increment, independently of network; rich peer transfer (24.10) after 23.3–23.5/23.7–23.11 transport/grants/reconciliation, and qualify 24.12/24.13 jointly. No mandatory metadata reader/writer dependency until justified; no version/release authorization.

### 24.1 Define canonical track metadata and field visibility

**Contract / acceptance:** Define a versioned, language-neutral shared Track Metadata object (proposed v1, canonical for Studio and Local Link). Core summary: stable track/media reference, title, contributor/artist, album, album artist, duration and cover reference. Optional music details: composer, featured artists, genre/style, release/creation date and year, track/disc numbers, language, BPM, musical key, time signature, copyright/license or credits when explicitly provided. Technical fields: container/codec, duration, bitrate (if known), sample rate, channel count, byte size and supported format; distinguish measured/parsed values from declared estimates. Optional plain/timed lyrics and attribution/source; optional explicit music origin (e.g. Resonance Studio, Suno export, local file, unknown), edition/version and published description only when reliable. No inferred service origin, fabricated artists/album art/lyrics, or treating an AI-generation prompt as a published song description. All optional fields can be absent; typed units, Unicode and bounded cardinality, per-field provenance and revision; no local path/account ID, generator secrets or raw job snapshot in the portable object. Keep content identity separate from mutable metadata and the per-playlist occurrence ID. Define exact schema, limits and valid/invalid fixtures before wire implementation.

### 24.2 Extract embedded metadata from ordinary and AI-generated audio

**Contract / acceptance:** Extend existing `src/TrackMetadata.h`, `src/Player.cpp` and Qt metadata probe, retaining existing title/artist/album/duration APIs. Build an offline capability matrix using actual MP3/ID3, FLAC/Vorbis comments/picture, MP4/M4A metadata, Ogg/Opus and WAV/RIFF fixtures where supported. Extract known text and artwork fields, standard lyrics and music/technical fields when present; different containers/export versions may omit them. Suno-generated downloads and other AI-generated files use the same local import path; inspect user-provided or synthetic equivalent exports before mapping vendor-specific fields. If a tag is absent, leave it unknown; no mandatory Suno account, API, scraping, automatic external cover/lyrics lookup, origin guessing or promise that every Suno export contains its cover/lyrics. Choose smallest existing/native parser path; evaluate a lightweight maintained tagging library only if Qt cannot provide required fields, with build/license/platform review. Reject malformed/oversized tags, duplicate/invalid values and unsupported encodings safely; media remains playable if enrichment fails.

### 24.3 Resolve local sidecars and explicit metadata imports safely

**Contract / acceptance:** Support selected, deterministic local companions (proposed same-basename .lrc and .txt for lyrics, versioned .json metadata, image for artwork or explicit user file picker), validate association, readable roots, provider grants and exact track identity; no arbitrary directory crawling, cross-track accidental cover matching, URL fetch, raw HTML/script, traversal or other app private storage access. Prefer explicit linked sidecar/Studio publication to fallback fields; album folder-art fallback is optional and unambiguous only, never overwrite embedded/user-selected cover automatically. Sidecar changed/removed is a distinct fingerprint and availability event; incomplete or unrecognized file shows missing/unsupported without erasing higher-priority data. Provide non-destructive manual add/correct/import metadata and attach lyrics/cover for a selected track, enabling local use even when vendor output contains no tags. No automatic tagging of the original audio file.

### 24.4 Persist metadata enrichment and provenance without altering source media

**Contract / acceptance:** Migrate existing `track_metadata` (URL, file size, modified, title, artist, album, duration) transactionally and preserve legacy rows, provider identities, saved playlist and plugin APIs. Use field-specific provenance and effective resolution: explicit local user override (including an intentional clear) > associated published Studio/explicit sidecar metadata for that field > reliable embedded tags > provider metadata > fallback filename for title only; technical measured facts stay authoritative. Imported linked metadata is a per-origin layer with revision, not a blanket overwrite. Absent/partial/failed extraction is not a delete; explicit removal/revert clears only that layer, may reveal older value, and cannot clobber unrelated user edits. Store a compact summary for list queries; separate larger lyric text, art references and technical/source details for on-demand retrieval. Maintain one canonical track mapping per verified local/provider identity while preserving distinct playlist entries. Persist local edits as DB overlays; explicit save/export copy with preview and format-specific capability belongs to 24.9; no silent writeback to original tags. Update only affected summary/detail and existing linked queue item in place, not playback transport.

### 24.5 Handle embedded, imported and shared artwork as bounded assets

**Contract / acceptance:** Reuse `src/ArtworkCache.h` and Qt `CoverArtImage`; maintain existing 384px/32 MiB/512-file thumbnail target (7.4, 7.9) unless measured and approved. Select front-cover type when present; user-selected artwork can override; otherwise meaningful file/album fallback. Store managed original or bounded detail derivative only if needed/authorized, separately from evictable thumbnail; do not treat thumbnail as source original. Validate image type, compressed bytes and decoded pixels before allocation, cap dimensions and worker decode cost, strip unnecessary EXIF/private ancillary metadata from derived shareable art, avoid active SVG/HTML and external URL loads; sanitize labels and show neutral placeholder on error. Content-hash/dedup artwork and derive per-display-size lazily, invalidate changed source fingerprint/revision without rescanning all tracks, do not delete original user images on eviction. Show cover in existing player rather than duplicate competing panels. Release nonvisible full-size decoded artwork upon final use per 24.13; persistent verified artwork remains untouched.

### 24.6 Display plain and synchronized song lyrics

**Contract / acceptance:** Store source text exactly including language, Unicode, line breaks and multiple verses; never translate or invent missing verses. Read known embedded plain/timed lyric tags where supported, selected Studio published lyrics, explicit sidecar/import or local user edit. Source-authored text is not proof of exactly sung words; expose actual source when relevant, especially Studio lyric text vs transcription; no automatic speech recognition, web lyrics fetch or compulsory AI. Support static text first, and timestamped lyrics (e.g. well-formed LRC or documented supported synced tag) only where valid, preserving original timing and optional offset; no fabricated sync. Parse bounded plain text/timestamps, no executable markup; reject impossible/out-of-range values or degrade to plain text with honest status. On demand Lyrics view with scroll, optional current line/highlight and tap-to-seek when trustworthy timing exists; follow media position/seek/pause/speed and selected active occurrence, no background polling/decoder interference or scroll hijack when user manually browses. Empty/instrumental tracks show clear unavailable/instrumental state only on opening lyrics; never clutter track list. Demand and release the lyric text/timed-line model only for an active consumer; when closed or replaced apply 24.13.

The local details worker accepts bounded LRC and versioned private companions per [the field contract](docs/library-performance.md). The dialog follows existing position signals, renders plain text and releases timed cues on close. This is independent of any Studio history schema.

### 24.7 Receive Studio published metadata through the local integration

**MP-02 implementation.** Current Studio history supplies completed paths, provenance and titles. Read public generation credits and lyrics from explicit local companions on demand. Do not interpret private draft or inference fields as published metadata. See docs/resonance-integration.md for the compatibility boundary.

**Contract / acceptance:** Match [Studio metadata architecture 24](https://github.com/YoungLionOrganization/Resonance-Studio/blob/main/ARCHITECTURE.md#240-published-track-metadata-and-lyrics). Keep same-device watcher, local path read-only history and smart playlist behavior (9.1–9.8). Read optional versioned public/published metadata projection after successful atomic commit; older records keep title and native file probe fallback. Only explicit completed-track projection, no wholesale project/archive import. Map approved title, artist/album/genre, BPM/key/signature, published lyric text, cover and optional technical/attribution fields; distinguish generated/request-derived info from confirmed audio facts, no arbitrary exposure of snapshot prompt, raw lyrics input, seed, model settings, private paths or diagnostics. Read-only ingestion neither launches Studio nor copies source audio; validate local art/sidecar grants and resolve missing data gracefully. Same-device changes to published metadata alone update selected track/detail and any authorized Local Link subscriber via 24.10; invalid or missing history must not clear previously valid information.

### 24.8 Present track details with progressive disclosure

**Contract / acceptance:** Keep library/playlist/queue rows compact: thumbnail, title, secondary artist/album when available and existing duration/actions; no new mandatory columns, generated-origin badges, BPM/key chips, technical panels or dense tag dumps per row. Now Playing surface shows existing larger cover/title/artist/album context; accessible Lyrics shortcut only where useful and one Track details / Şarkı bilgileri action in current overflow/menu, not competing navigation. Details uses adaptive native/QML sheet or side panel on desktop, full-height sheet/page on narrow phones, keyboard/D-pad-friendly TV; preserve selected track and transport while browsing another track. Default Overview tab: artwork, summary, relevant album/credits/style/date and meaningful music facts; separate Lyrics view and collapsible Details (technical/source/optional fields), no empty sections or raw JSON as primary UI. Edit action is explicit; copy individual values where useful. Preserve scroll/selection, async loading/errors and no metadata flicker on late results. Light/Dark/System existing tokens, i18n of labels (not user content), EN/TR/AZ and other existing catalogs, accessible names/contrast/touch/TV focus. Test long text, mixed/RTL Unicode, missing metadata, narrow/wide and theme changes without increasing default list density. Detail/lyric panel lifetime and immediate release on track/view changes are required by 24.13; no hidden preloaded views.

### 24.9 Support explicit metadata editing and portable export

**Contract / acceptance:** Edit non-technical public fields, lyrics and artwork as app-local overrides with preview, reset to source and cancel; show provenance and unavailable/unsupported fields. User-initiated export offers unchanged audio + versioned metadata/lyrics/cover sidecars, or a new file with embedded supported tags/art/lyrics when proven format writer preserves audio quality and existing non-private tags as expected. Explicit collision/overwrite consent for destination copy; no re-encode audio unless a distinct user-requested conversion, no mutation of source on scan, sync or ordinary edits. Warn that target container, tag reader and sidecar consumers may not preserve every field; test round trip and warn instead of discarding unsupported lyrics/art. Exclude private Studio project/seed/model/prompt from public export; inspect raw embedded bytes/unknown tags for disclosure before proposed sanitized export, do not promise redaction on an uninspected original. Playback and library remain functional without writer dependency.

### 24.10 Synchronize rich metadata, artwork and lyrics through Local Link

**Contract / acceptance:** Extend 23.4–23.11 with negotiated Track Metadata v1 capability (proposed capability key `track-metadata-v1`), common schema and field/asset grants; older peers receive compatible core summary, not unexpected fields/chunks. Track metadata revision is owner-scoped, durable and monotonic independently of audio digest and ordered entry IDs; a changed metadata record advances affected collection snapshot/revision so linked subscribers reconcile without re-downloading unchanged audio or rebuilding queue. One-time copy is a snapshot; linked playlists receive authorized title/artist/etc updates and explicit field removal/tombstone; scoped merge preserves local overlays and last-good data. User-facing sharing preview distinguishes basic metadata, cover art, lyrics and audio; allow per-link/per-peer consent, cover optional within selected metadata sharing, published lyrics opt-in (especially Studio). Cover is a bounded hash-addressed separate asset (byte size/type/digest + approved request) using existing authenticated transport; send lyrics as bounded plain/timed data; no base64 images/audio in control frames or remote URL dereference. Metadata-only mode can receive approved covers/lyrics before audio exists; audio-on-demand and auto-download remain separate policies. Raw original audio can itself contain embedded lyrics, images, comments or private identifiers: inspect/describe known embedded tags at approval, if optional embedded artwork/lyrics are excluded, require an explicit change to the grant for original bytes or a verified sanitized export with distinct digest; prohibited private Studio fields/secrets require sanitized export or block, never a broader grant. If unknown/unsupported tags prevent privacy validation, explain the limitation and block policy-incompatible sharing rather than promising redaction. Never treat an audio grant as automatic disclosure of sidecars, private Studio data or raw history. Revoking grant stops further retrieval and removes that origin's managed shared-only projection according to policy without deleting user-owned local copies or claiming recall of previously received bytes. Incoming/serving background metadata records use bounded staging and durable commit with transient buffer release (24.13), not UI detail materialization.

### 24.11 Bound indexing, metadata search and UI memory

**Contract / acceptance:** Reuse 7.2/7.5/7.6 paged models; keep normal list queries small and optionally search indexed title/artist/album/genre; advanced lyrics text indexing opt-in and bounded separately, never index/private-log Studio prompts. Cache metadata against file/provider and published metadata/asset revision, coalesce event changes, only rescan changed track, avoid decoding all covers or lyrics at startup. Background/offloaded I/O/tag parsing, bounded worker-owned DB updates and generation-aware cancellation, lazy load details/lyrics/art visible on selected track; unload inactive detail assets and lyric models as appropriate, adaptive cache/concurrency with playback-first policy. Do not duplicate full metadata in active queue/extension snapshots; provide backward-compatible selected-track accessor. Measure actual 400/5k/10k library, 100k synthetic paging separately, low-memory Android, artwork cache and frame time, seek/playback glitches and startup; no hardware or vendor service dependency. Unloading + Lazy Loading is mandatory by 24.13: no full-detail previous-track cache or automatic whole-library metadata prefetch; auto selection may tune only bounded summary/visible asset resources and concurrency, not waive the last-consumer release.

### 24.12 Qualify metadata round trips and cross-device compatibility

**Contract / acceptance:** Use synthetic or user-authorized MP3/FLAC/M4A/Ogg/WAV examples with cover and lyrics, Unicode/long text, varied missing/vendor-style tags including available Suno export example only if permission and fixture exist; actual fixture behavior decides vendor support. Test metadata migration/preservation, sidecar edits/missing, malicious tags/images/lyrics/paths, user override and reset, same audio different metadata revisions, duplicate playlist occurrences, art eviction and recoverability, empty/instrumental, plain/timed malformed timing, accurate seek and stale callbacks. Verify Studio completion and metadata-only edit propagate to same-device Player and approved LAN peers, including cover/lyrics before audio and unchanged-audio dedup, discontinued permission and private embedded-tag warning, older peers, interrupted/missing data and rejoin. Confirm real desktop and Android phone/tablet/TV UI readability, keyboard/D-pad, QML shell compatibility and playback continuity; measure resource budgets; keep unsupported format/provider gaps explicit, no manufactured support or checkbox completion. Include the explicit lifecycle/counter tests and real memory qualification of 24.13.

### 24.13 Enforce demand-only metadata lifetime and immediate unloading

**Contract / acceptance (owner clarification 2026-12-15; mandatory Unloading + Lazy Loading default, not optional tuning):** Treat persistent on-disk metadata and resident UI/playback metadata as separate lifetimes. At launch, library scan/import, queue construction and Local Link discovery, do not materialize rich records/lyrics/decoded artwork for all tracks or eagerly open/tag-probe every audio file. Keep only necessary lightweight identifiers, filename/title fallback, already indexed summary (e.g. artist/album/duration) in bounded paged/visible list models; use cached provider summaries when already available. Only visible optional thumbnail requests may be made; no all-row image decode, no full-table `SELECT *`, no full rich QVariantMap in queue or bulk QML properties. First playback/current media-session consumer reads only the summary/cover/fields actually displayed or needed by the active backend; full details, lyrics (including parsed timestamp arrays), higher-resolution cover and source/technical fields load only when the user opens the corresponding view for the playing or explicitly selected track. No automatic rich next/previous-track prefetch, startup metadata sweep or background fill-cache loop. A deliberately user-requested metadata index/export/import or authorized sync is a separate bounded worker operation: stream/commit records or chunks, release each payload after transaction/transfer; no retained all-track UI copies, stop/cancel when requested. Never disable real local playback if metadata is unavailable.

**Lifetime/state contract:** Define owned per-track leases or minimal equivalent with track identity + metadata revision + request generation and specific consumers (active playback display, explicit detail/lyrics panel, explicit selected record, bounded transfer/export). States: absent → requested/loading → resident only while leased → releasing → absent, plus failed/cancelled. When playback changes A→B, immediately invalidate A's playback requests and release playback display references, full metadata/lyrics/time indices, high-resolution decoded art, text/cover buffers, model roles, reader/decoder resources and view-specific objects; request B only for active needs. If an explicitly open user-selected panel is still showing A, it may keep only its currently needed fields as an independent active lease; default now-playing panels follow B and release A, and closing the final A consumer must release all A detail allocations. Crossfade may retain audio deck data until its legitimate lifetime ends but must not pin unrelated metadata. Stop/clear queue, close details/lyrics, hide/unload detail view, change selected track, suspend or disable source/feature release the corresponding leases promptly, cancel pending jobs and clear references. Reject stale asynchronous completions (including A→B→A, revision changes and deletion) before retaining payload or emitting UI changes; transfer worker buffers separately bounded. Reopening a view/replaying A rereads persisted metadata on demand. Do not implement a previous-track/full-detail LRU/MRU, idle grace-period prefetch or hidden QML duplicate; restrict reusable in-memory caches to bounded lightweight summaries and truly visible thumbnail/decode budgets (release offscreen references); disable/bypass full-resolution UI image cache where needed. Destroy/unbind QML Loader/model/connection objects and any temporary `QImage`/`QPixmap`/lyrics models or tag-reader ownership on final release, use Qt thread-safe deferred deletion where needed. Persistent SQLite records, approved disk artwork/lyric assets, original audio and user edits remain intact; cache eviction is never file deletion. OS page cache, allocator retained arenas and Qt media backend private buffers cannot be promised to drop RSS immediately; verify app-owned object/byte counts and meaningful memory plateaus, not a fabricated absolute RSS drop.

**Acceptance / instrumentation:** Add counters or test-visible owner state for rich reads, active leases, resident detail/lyric/image bytes, outstanding jobs, stale drops and releases (no lyric/prompt/secret logs). Test a 10k-track library launch with no eager rich reads and only bounded lightweight summary pages, unplayed/no-panel tracks with zero resident rich payload, playing A without details then opening/closing A lyrics/details, A→B with final A lease gone and A payload count zero after cancellation/deferred-delete completion, rapid A→B→A with delayed A response, selected non-playing item then close, two explicit consumers of same track and final-release behavior, queue clear, app suspend/exit, local metadata-only edits and Local Link transfers without full collection materialization. Assert no image/lyrics decode for closed views, no full-detail historical cache, no lost persistent metadata/offline records; repeat transition/open-close cycles (e.g. 100+), measure peak/plateau RSS/PSS and actual app-owned metadata bytes, frame/start times and real playback continuity on desktop and Android physical device. Compare baseline vs unload+lazy, include failures and platform gaps; no release or completion claim from document-only change.
