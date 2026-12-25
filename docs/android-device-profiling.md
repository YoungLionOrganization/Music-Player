# Android device profiling

This is a manual, repeatable device test protocol, not a claim of measured performance.

## Setup

1. Install the baseline release APK and then the candidate APK in separate test runs. Back up any important playlists first. Use the same device, Android version, storage location, audio corpus and settings.
2. Enable USB debugging and authorize the computer. Install Android platform-tools and Python 3.
3. Prepare folders of 400 and 5,000 real, decodable audio tracks on internal storage or SD card. Use a disposable corpus for deletion/rename tests.
4. Open YoungLion Music Player. Run:
   `python3 tools/android-profile.py --seconds 60 --output android-perf`
   If multiple devices are attached, add `--serial SERIAL`. Use `--phase scan_400` to capture just one phase. The script never clears app data or changes device settings, apart from resetting app frame counters.

Press Enter and immediately perform the prompted action. Repeat each phase at least three times. The script records device model, Android version, app version, sampled PSS, CPU lines, raw gfxinfo frame stats, and aggregate scan duration logs. PSS sampling is not a true allocation peak; gfxinfo may not cover all Qt rendering paths. Use Perfetto for detailed frame scheduling/GPU analysis. No external battery or GPU metrics are inferred from these samples.

## Acceptance checks

| Phase | Action / observation |
| --- | --- |
| Idle | App open, no playback; baseline PSS/CPU |
| Scan 400 | Import through SAF, wait for completion; record collect and total time |
| Rescan 400 | Add, modify, remove a disposable local file; rescan; confirm new/changed entries and only provably missing source members removed |
| Scan 5000 | Import a large directory, then repeat; verify no duplicate URIs |
| Search/scroll | Type, clear, and repeat queries; jump to last row; inspect dropped frames |
| Background playback | Play, press Home, lock screen for at least five minutes; use notification controls; verify headset disconnect pauses |
| Low power | Compare playback with heavy visualizer vs low-power mode |
| Metadata | Open Track information on known tagged files; check title, artist, album, duration and embedded cover; reopen and modify a local file |
| Provider alias | Import same file through MediaStore then SAF and vice versa; verify official URI identity where available; check both remain playable |
| Lifecycle | Rotate, background/resume, pause, stop, relaunch; verify position and queue; test denied/revoked permissions and audio focus changes |

Record elapsed time and playback glitches for each run; do not compare synthetic empty files to real audio decode. Device process death is not seamless playback recovery: the current Qt engine lives in the app process. Force-stop must stop playback.

## Known boundaries

The source reconciliation is deliberately conservative: legacy imports are pinned, missing inaccessible subtrees are retained, and remote/SAF/MediaStore removals are not inferred. Metadata inspection and explicit local indexing use one asynchronous Qt media load at a time. Local indexing skips unchanged fingerprinted tracks, supports cancellation, and uses bounded keyset iteration. MediaStore tags are read in the import worker without decoding every audio file. SAF-only bulk metadata and provider revision handling remain incomplete. Artwork cache uses scaled JPEGs (384 px, 32 MiB/512 files target) and oldest-write eviction; provider revision tracking and true read-based LRU are follow-up items. Cross-provider deduplication only merges new scans with an exact official MediaStore URI identity and retains the first discovered URI; existing duplicates, unmapped providers, and permission failover require further work. The Android lifecycle changes must be verified on physical devices.

## Mobile render and session budget

Android uses a 30 FPS animation target (20 FPS for scope/nebula), bounds
Nebula mesh detail, avoids simultaneous visualizer layers during switches and
suspends visualizer collection when the activity is not active. Desktop
rendering keeps its existing budget. The media session batches redundant
signals and uses Android's playback position extrapolation, with immediate
updates on material state changes and seeks. Spectrum window coefficients
are cached by frame length and sample rate. These are code-level savings;
measure on real hardware using the protocol above before claiming gains.

Provider collection checks cancellation during JSON decoding, sorting boundaries
and URL conversion. Partial Qt playback metadata no longer erases MediaStore
fingerprints or nonempty tags; identical metadata updates avoid rewriting rows.

## MP-01 start and handoff trace (#67)

The reported MP3 stays silent at 0:00 through pause and resume. Moving the
slider starts it. The original MP3, APK revision, provider, route and device
are still unknown. Preserve a private copy of the smallest reproducer and
its fingerprint across sessions. Keep it out of Git and CI logs.

Enable `younglion.playback.info=true` in Qt logging rules for a diagnostic
run. Filter logcat to that category. Record the APK commit, Qt patch,
backend, device, Android version, provider and route separately. The trace
uses milliseconds since Player construction. Intent 0 means stopped, 1
paused and 2 play requested. A focus token of zero means no active Android
request. Route means a device was resolved. Neither this flag nor the
first decoded PCM buffer proves the sink played the opening.

1. Start cold through MediaStore, then SAF and Open With. Record Play,
   foreground promotion, grant or denial, deck, generation, status,
   first PCM frame count, first advancing position and audible opening.
   Compare the displayed counter with position. Repeat warm and locked,
   on speaker and Bluetooth, with analysis on and off.
2. If stalled, record the last event before pause, after resume and before
   one diagnostic seek. Repeat from a fresh launch without seeking for
   acceptance. Test denial, explicit retry, Stop before grant, transient
   loss and disconnection. Check both controls and actual audio.
3. Compare manual skips and automatic end with distinct and repeated URIs.
   Record focus token, service, wake lock and noisy receiver across each
   handoff. Confirm release at final end. Check the persisted selection
   before the periodic save and restore without autoplay.

Desktop control on Debian 13 with Qt 6.8.2 and FFmpeg 7.1.5:
`ffmpeg -f lavfi -i sine=frequency=440:duration=5 -ar 44100 -ac 2 -b:a 192k reference.mp3`.
Open the file through MPRIS with `QT_LOGGING_RULES=younglion.playback.info=true`
set on the player, pause and resume. On a PulseAudio virtual output, deck A
returned 47 frames 32 ms after Play and reported position 52 ms at +66 ms.
The monitor contained nonzero PCM. This control did not reproduce #67.

## MP-02 grant latency (#75)

Run GrantQueueTest with the JDK 17 commands in the Android workflow. It holds the first callback, submits 400 distinct keys twice and verifies insertion order and in-flight deduplication. This measures scheduling behavior only. On hardware compare 1, 100 and 400 SAF selections, shared tree grants and temporary-only access. Check first sound and Pause latency while the provider is busy, verify intentional queue duplicates and retry after restart. The single worker holds at most 512 permission keys. A full queue can leave access temporary and logs a warning without the URI.
