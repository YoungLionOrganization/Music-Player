# Physical acceptance · PENDING

MP-01 and MP-02 · Issue [#67](https://github.com/YoungLionOrganization/Music-Player/issues/67) is unresolved on hardware. The original MP3 stalls at 0:00 through pause/resume until a seek. Neither CI nor a diagnostic trace establishes audible output.

## Reference APKs and reproduction

Private ARM64 debug builds, version 0.3.0 (3000), package xyz.younglion.musicplayer, minimum API 28, compile API 35, packaged target API 34. SHA-256 digests

```text
b94264d3596a29fb78a69686f6345a311df795f14ea82e3367c80905c03e4996  diag.apk
a7f6d1c87d4680c7e804c4d682c7f2cca45594685f3961b86e421abaffbcb36c  clean.apk
f43126524c34c7c828dc37c5a0b6f9ccdfa87742c1d79e4415311b047eec230f  shared debug certificate
```

Use the private MP01-prebuilt-guide.zip or copy [tools/mp01](tools/mp01) outside Git. Copy [android-profile.py](tools/android-profile.py) alongside mp01.py. Keep all APKs, keys, media and evidence outside the repository. The diagnostic patch adds MP01TRACE and opt-in file queues. The clean copy has no patch. The repository patch omits trailing spaces on blank context lines.

To rebuild the historical pair on Linux use Git, CMake 3.21+, Ninja, JDK 17, Android SDK 35, Build Tools 35.0.0, NDK 26.1.10909125 and Qt 6.8.3 desktop and Android ARM64 with Multimedia, Quick Controls and SVG. Set ANDROID_HOME, QT_ANDROID and QT_HOST_PATH to the SDK, android_arm64_v8a and gcc_64 roots. Run in the private copy with one debug key. Skip both builds for supplied APKs. Record actual hashes and target SDK from aapt2 dump badging because Qt can ignore the CMake target variable.

```bash
bash build.sh diag
bash build.sh clean
apksigner verify --print-certs diag.apk
apksigner verify --print-certs clean.apk
```

For fresh fixtures run the following once with FFmpeg. For MP-02 repeat with the actual candidate revision and matching capture helper REV and build.sh rev in a separate copy. Review and retest patch applicability. Never attribute historical measurements to newer builds.

```bash
mkdir -p tones evidence
cp -n results.csv evidence/
for pair in A-440 B-660 C-880; do
    ffmpeg -n -f lavfi -i "sine=frequency=${pair#*-}:duration=12" -ac 2 -b:a 192k "tones/MP01-$pair.mp3"
done
```

## Additional hardware checks · PENDING

Repeat Bluetooth disconnect with wired headphones. Verify no speaker leakage or automatic restart on reconnect. Lock the screen during playback for five minutes, compare notification, lock screen and headset play/pause, metadata, Next, Previous and seek with the actual entry. Check transient loss, permanent loss, late gain after Pause, service failure and resume after backgrounding. Save focus tokens, foreground state, position and audible timeline. Report app termination separately.

On Linux (PipeWire and PulseAudio), Windows and macOS switch default and selected devices at 44.1 and 48 kHz during play and overlap. Check volume, route loss, suspension and shutdown. Capture actual output for missing or doubled samples across compatible boundaries with blending off. Record unsupported modes explicitly. Compare CPU, frame times, GPU memory and mobile power in active, hidden, static and low-power modes. Check narrow and wide layouts, keyboard, D-pad, touch, reduced motion and assistive technology. Record hardware, build and backend with each observation.

For 4.7.2, choose a low nonzero level and use **Playback options → Mute** during a blend. Check that playback advances silently. Change outputs, suspend and resume, then disconnect the selected device. Check for speaker leakage and unintended resume. Restart while muted, verify silence and no autoplay, then choose **Unmute** while paused. Check the original level and play only on command. Repeat with the volume slider at zero. Record the routes, focus events, entry ID, position and measured level at each step.

For [#89](https://github.com/YoungLionOrganization/Music-Player/issues/89), use generated tones at a safe listening level. Set the master to 0.7 and crossfade to 1,000 ms. Play a 44.1 kHz MP3, skip to a 48 kHz FLAC, then interrupt about 135 ms into the blend. Try Next, Previous, seek, pause and switching effects off separately. Repeat with Mix. While the active deck recovers, repeat the current volume, raise it, reduce it and mute. Compare a consented hardware capture with an uninterrupted run. Record the active entry, gain timeline, sample discontinuities, clipping and backend underruns. Check stop and focus loss immediately silence playback.

For a separate Linux software check, configure with testing enabled, libpulse development files, Python 3, `pulseaudio`, `pactl` and `parec`. Run `ctest --test-dir build -R '^output-routing$' -V`. The fixture starts a private server and checks a generated tone on virtual output monitors. Expect a row change with the same selected device, nonzero signal on the requested monitors and system routing after removal. This leaves the hardware checks above pending.

For 4.8.1, use the same Linux setup and run `ctest --test-dir build -R '^(pcm-integrity|stereo-output|output-routing)$' -V`. The stereo test plays five-second WAVs at master 0.375 with transitions off. Expect 440 Hz left and 880 Hz right on Primary (44.1 kHz), then 660 Hz left and 1,320 Hz right on Other (48 kHz) after automatic advance. Manual return restores the first pair. Compare the entry IDs, playback generations and monitor readings.

Each capture skips 250 ms of monitor startup and checks the next 250 ms once. Each S16 channel needs RMS of at least 100, absolute peak below 32,767, less than 10 ms of consecutive zeros and at least 90% of its power at the expected frequency. These thresholds apply to the generated steady tones only. Record any failure with the rate, channel and reported metrics. Keep boundary and physical measurements separate under 4.8.2.

Test revision [bcfa5665203273d5f26b4b762ad9574fc4162dc5](https://github.com/YoungLionOrganization/Music-Player/commit/bcfa5665203273d5f26b4b762ad9574fc4162dc5). [CI](https://github.com/YoungLionOrganization/Music-Player/actions/runs/51129905927) validated an unsigned ARM64 APK and skipped signing and upload. The download in the project README points to an older release.

**Start with the original failure.** If you only have a phone, do section 1 now. If you can run just one computer-assisted session, do sections 1–4. Send failures as soon as you have them. A failed or partial run is useful. Keep the original file and the old app available until the regression is understood.

## 1. Preserve the 0:00 case before changing apps

1. Note phone model, Android version, app version, APK origin/build if known, audio output, visualizer, source and approximate frequency of the problem. Use an alias such as X for the affected MP3. Keep an unchanged copy privately. A same-length or same-bitrate tone alone does not establish equivalence.
2. Use a comfortable low volume. Disconnect Bluetooth for the speaker run. Close other audio apps. With permission, use a second device to film the phone display and speaker together. Keep notifications, private titles, other people and conversations out of frame. Android screen recording may omit output or affect playback, so record what you actually hear. Do not record while driving.
3. Start the original app cold (Android Settings → Apps → YoungLion Music Player → Force stop, then reopen). Choose X as a fresh queue entry at zero, not a restored offset. Start the recording before selection. If selection already starts playback, do not tap Play again. Otherwise press Play once. Wait 10 seconds without touching the slider. Record the counter, sound and play/pause icon separately.
4. If frozen, pause for 3 seconds, resume once, and wait another 10 seconds. Note whether audio and time both stay at zero. Only after recording the stall, try one small forward seek and note whether sound starts. Label the run **diagnostic seek**, never a pass. Start the next trial from a new zero-position entry.
5. If X is unavailable, identify a file that reproduces this same sequence on the original build. If neither reproduces, record the attempted cases and number of trials. Do not substitute an unrelated successful tone.
6. If sharing is permitted, send the smallest reproducible MP3 privately here. Otherwise keep it on the phone and supply the original and candidate evidence for the same file. For an optional local fingerprint run `python3 mp01.py hash "/path/to/X.mp3"`. Keep filenames and unredacted logs private. Do not post the song on GitHub.

## 2. Install the prebuilt diagnostic APK

Both APKs are private, debug-signed ARM64 builds. Only diag.apk includes diagnostic.patch. Keep each APK beside mp01.py on your computer. The private prebuilt kit includes build records and a blank results.csv. Extract into a new folder so you preserve any existing results.

**Phone only** — After section 1, use a spare compatible phone without YoungLion Music Player installed. Download diag.apk and open it from Downloads. If Android asks, allow this source to install apps only for the installation and revoke that permission afterward. Keep Play Protect enabled. Record a fresh start of X using the steps in section 1, then repeat on clean.apk by opening it and choosing Update. Save the clips and note which build each used. This gives useful initial evidence. The trace and local fixture tests below need a computer.

**Computer-assisted run** — Install Python 3.9+ and Google's standalone [Platform Tools](https://developer.android.com/tools/releases/platform-tools). Put the extracted platform-tools directory on PATH. Open two terminals in the extracted MP01 folder. On Windows use py -3 in place of python3. No Qt, Android Studio, SDK build tools or compilation is needed.

On the phone tap Settings → About phone → Build number seven times, then enable USB debugging in Developer options. Connect one phone by data cable and authorize your trusted computer. Run

```bash
adb devices
adb shell getprop ro.product.cpu.abilist
adb shell pm path xyz.younglion.musicplayer
```

Check for one authorized device and arm64-v8a in the list. If the last command shows a package, stop unless it is the test installation from this kit. Preserve the existing app and data. Use a spare phone if the signing keys differ. Keep serials private.

```bash
adb install diag.apk
python3 mp01.py tones
```

Wait for Success. If an installation error appears, stop and send the error. On Android the three 12-second synthetic MP3s are in Music/MP01. A is 440 Hz, B is 660 Hz, C is 880 Hz. They start with sound. Allow Android to index them. If missing in the library, check Files, wait or reboot and scan again. Keep X separate. Copy X to Music using Files if required. Keep its contents unchanged.

## 3. Confirm evidence capture before the long run

Use two terminals. In terminal 1 run:

```bash
python3 mp01.py capture smoke diag.apk
```

Wait for “Capturing”. In terminal 2 run:

```bash
python3 mp01.py cold
```

This force-stops only the test app and launches its main activity. It does not clear app storage. On the phone set Settings → Audio transitions → Off — instant, Shuffle off, Repeat off. Use Add music → Add files to queue… → system Files → Music → MP01 → A. Open Queue and tap A once. Listen for five seconds, pause for three, resume. In terminal 1 check for lines with `play`, `focus-request`, `focus-result`, `first-pcm` and `first-position`. Press Ctrl+C in terminal 1. Verify `evidence/smoke/device.txt` and `trace.txt`. If you hear audio but get zero events, check the diagnostic APK and ADB connection. Send the error or empty trace and stop the long run until capture works. If the app stalls, missing PCM or position events are important evidence.

Every test gets a unique ID. Start terminal 1 before launching or selecting, for example `python3 mp01.py capture SAF-X-01 diag.apk`. Ctrl+C ends that capture. The helper checks the installed APK hash where supported and retains only matching event patterns. It never clears logcat. Mark manual actions in terminal 2 with `python3 mp01.py mark SAF-X-01 before-play` or record them in the CSV. If phone and computer clocks differ, use the video or trace event order. Do not invent exact times.

Use one CSV row per trial. Include the case ID, build, entry order with duplicates, route, provider, visualizer, transition settings, actions, observed position and sound, pause/resume, unexpected repeats, any seek, final selection and PASS / FAIL / BLOCKED / NOT RUN. Enter unknown if unmeasured. In traces, ms is relative to Player creation, positions are milliseconds and entry indices start at 0. Intent 0 is stopped, 1 is paused, 2 is Play requested. Compare the generation, deck, focus token, grant, status, first frames and position to what you heard. Route true indicates a resolved output device. PCM and advancing time alone cannot establish audible output.

## 4. Required starts, recovery and restore

Use a disposable test queue. Only clear the queue in the test install. On each fresh trial pause, use Queue → Clear queue and wait for the empty state. For a cold trial run `python3 mp01.py cold` before selecting. For a warm trial keep the process alive and select a new entry. Never prepare a zero start by dragging the slider.

| ID | Source steps |
|---|---|
| MS | Add music → Find music on this device… → grant Music and audio → Library → track menu → Add to queue. Select the entry in Queue. Check for MediaStore in the trace. |
| SAF | Add music → Add files to queue… → Android system picker → internal storage → Music → select X. Tap the queued entry. Use a document provider and look for document in the trace. |
| OPEN | In Android Files, select X → Open with → YoungLion Music Player → Just once. The app starts it automatically. For cold Open With, force-stop without relaunching using `adb shell am force-stop xyz.younglion.musicplayer` first. |

Record both the action and actual provider. The picker may return MediaStore. If both paths show MediaStore, try the system picker's internal storage document tree instead of Recents. Report any unresolved overlap. Open With can also resolve to either kind.

- For X run each source cold and warm. Compare speaker and Bluetooth, normal visualization and Settings → Visualizers → Low-power mode. Repeat the failing configuration three times, counting successes. Run A as a control for each provider. Start at 0, wait five seconds, pause three seconds, resume and verify progress for five more seconds. Require an audible intact opening, a moving counter, silence during pause, no duplicate start and no corrective seek. Use section 1's stall procedure if it fails.
- For MS and SAF separately, use A. Pause at about 5 s, note the exact position and queue index, press Home, wait 3 s, then run `python3 mp01.py cold`. Verify the same selection and offset with no autoplay. Press Play. Confirm it continues from the saved position. Repeat and immediately choose another entry during load. No old offset should move the replacement. An automatic restore seek is expected here only.
- For permission recovery, use disposable media only. Pause, revoke the test app's Music and audio permission in Android Settings, reopen and try that same MediaStore entry. Record the result. Restore permission and press Play on that entry once. For SAF, if an individual document grant can be withdrawn and restored, repeat. Otherwise report it untested. A provider may retain access or assign a new URI. Do not infer a failed-access test from a revocation that still plays. Do not clear app data. Section 6 gives a deterministic missing-file retry.
- For focus, start A with Bluetooth connected, then disconnect during playback. Verify immediate pause and silence on the speaker. Press Next and Previous without Play. Stay silent. Reconnect and explicitly play. Test an interruption by another audio app or a timer with a safe volume. Record whether focus was lost, ducked, or retained. After manual pause, closing the other app must not restart playback. Try Play then immediate Pause/Stop during loading. No late grant should restart it. If the system denies focus, save the trace and try an explicit Play after access returns. Record denial as untested if it never occurs.

## 5. Manual controls and natural end

Add A, B, C separately in that order using Add files to queue. Keep shuffle and repeat off initially. Run separately with in-app controls and notification/headset controls, including the locked screen. Do not use a media key when an unrelated app owns the active session. Optional ADB keys for a controlled test are `adb shell input keyevent 87` (Next), 88 (Previous), 126 (Play), 127 (Pause) and 86 (Stop).

1. Pause A. Next should select B silently. Previous should select A silently. Play should begin A. During playback, Next should advance once. Previous on B before 3 s should return to A. After 3 s on a seekable B it should restart B. Check labels and enabled controls against the selected entry.
2. Test rapid Next → Next and Next → Previous immediately, then roughly 80 and 600 ms apart where practical. Use trace timestamps for actual spacing. Expect C and A respectively from A. With manual Fade enabled, repeat from C within the first three seconds. Previous twice should reach A. Previous then Next should keep C. During a pending return to A, verify another Previous cannot cancel it. Stop during a pending skip. No stale activation should follow.
3. Add A twice as distinct queue rows, then B. While dragging the slider on the first A, press remote Next. Release. The second A must start near zero. Repeat A → B and a long → short change. A normal drag on an unchanged track should seek once.
4. Start A and let it finish **without pressing Next**. Verify exactly one advance, the intended next entry, no duplicate opening and continuous focus/service through handoff. Let the last item finish. No restart with Repeat off. Previous after the end should select the previous item silently. Repeat with a one-item queue, Repeat all for wrap, and Repeat one for automatic replay. Test manual Next separately while Repeat one is on.
5. If you have a trusted live HTTPS audio stream, append it after A using Add music → Add a stream… . Confirm the seek bar is disabled. Press Previous before and after 3 s in separate runs. Both should return to A. Never send credentials or stream URLs. Mark unavailable if the stream fails to load or is seekable.

## 6. Local transitions, interrupted fades and failures

This revision only blends two seekable **file** URLs. MediaStore and SAF content URIs should switch directly even with transitions enabled. Repeat a provider handoff with blending enabled and record the fallback. Do not count it as a two-deck pass.

The diagnostic build alone can seed local file entries with Android's debug-only run-as. First clear the disposable queue in the app and press Home. Then in terminal 2 run:

```bash
python3 mp01.py seed normal
python3 mp01.py cold
```

Start a capture before cold. Expect A, B, C in Queue and `file` in the trace. If the queue is populated already the fixture will not replace it. If run-as is denied, check that diag.apk is installed. Do not root the phone. Repeat the clear, Home, seed, cold sequence to change presets.

- Test Off, Fade out / in, Linear crossfade, Equal-power mix. Set duration 4 s when enabled. Turn on both Automatic transitions and Transitions on manual track changes. For each mode record separate A → B natural and manual handoffs. Then disable one switch at a time to check direct fallback. Re-enable both switches before testing interruptions and late appends. Look for prepare-auto or prepare-manual, handoff, deck change and one generation change. Off should switch directly. Fade should fade down then up near the end. Crossfade and Mix should overlap intentionally. Listen for missing tails, silence, duplicate starts, clicks and gain jumps. Keep master and device volume fixed.
- In separate runs interrupt an overlap by Next, Previous, seek, Pause, Stop and disabling effects. Check for sudden boosts, stale audio or extra advances. Pause or Stop must silence immediately. After handoff, pause and press Home promptly. Relaunch within 10 s and check the persisted selection. Do not use force-stop as a substitute for a normal pause/save.
- Run `seed append` instead of `seed normal` for late append. Only A initially appears. This fixture calls the public enqueue command once at about 9 s to add B. With 4 s automatic blending, verify one transition. Repeat with Off. Record late-append and actual handoff.
- Run `seed missing` before any repair. The queue contains A, a missing file, C. For each mode play A to natural end. Compare the tail to Off. Failed preparation must not cut it short or get stuck retrying. Then try manual Next while A plays. The failed entry must remain selected. After a manual failure pause if needed, press Home and cold-launch to check the persisted index. For the final retry leave that failed entry selected, run `python3 mp01.py repair` in terminal 2 and tap Play once. Expect B with no queue duplication. The repair writes only the reserved missing fixture. Do not re-seed missing after repair.
- Record speaker output externally if safe, especially for synthetic tones, transitions and failures. Include about 5 s on each side of a switch. Disable automatic level adjustment on the recorder if possible. Report any recording limitations. Avoid sharing copyrighted audio or sensitive screen contents.

## 7. Metadata and device measurements

Use a disposable test library. For actual device performance use real decodable files and record counts, storage type and device conditions. Do not multiply copies of one song and call them a real library. If only a smaller library is possible, state the count.

1. With the app open, run `python3 android-profile.py --seconds 60 --output android-perf --phase idle --phase scan_400 --phase rescan_400 --phase scan_5000`. Prepare a matching folder before each prompt, press Enter, then immediately use Add music → Scan a folder… . For rescan use the same folder. Wait for completion. Choose a longer recording duration via --seconds if the scan runs longer. For 10,000 files reuse --phase scan_5000 in a separate invocation and explicitly label the timestamped run 10k in your results. No scan_10000 option exists.
2. Run `python3 android-profile.py --seconds 300 --output android-perf --phase background_playback --phase low_power_playback`. During background playback lock the screen and test controls. During low-power playback use the matching setting. Run a separate `--phase search_scroll` session and label it “switches”. Switch tracks 100 times if possible, open Queue → track menu → Track information and close it repeatedly. Alternate tagged and untagged files and A → B → A. Record completed count, time, lag, crashes, wrong cover or lyrics and audio interruptions. The profiler resets frame counters and samples CPU and memory. It does not capture audible output. Repeat comparable runs three times where possible.
3. Check that opening another selection replaces stale fields, and closing and reopening does not leak the previous song's data. A deliberately selected detail panel may stay on its chosen song when playback moves. Local .lrc access is limited to file paths. Do not expect a sibling file to be accessible through a document URI. Keep Studio absent or stopped. Verify that ordinary saved playlists and the current queue stay unchanged through scans. The separate desktop Studio tests already cover the read-only history import.

## 8. Confirm the unmodified candidate and return evidence

Pause and clear the test queue, then press Home. Install the supplied clean.apk over only the test installation you created here.

```bash
adb install -r clean.apk
python3 mp01.py capture clean-MS-01 clean.apk
```

Repeat the original failing source, MS and SAF starts, pause/resume, restored position, controls and any failed or timing-sensitive case. The clean build has no forced diagnostic logging or seeding. Zero diagnostic events here are normal. Keep the APK hash, video and observations. If the clean and diagnostic builds disagree, flag that difference. The pinned Qt version is 6.8.3. If a newer compatible Qt patch is available, repeat the failing scenario separately and identify the exact version and APK hash.

Review the evidence locally. Include only redacted results, trace folders, build manifests, safe clips and selected profiler runs. Keep APKs, raw logcat, device serials, private paths, listening history, keys, account details and audio you cannot share out of the upload. Put selected profiler folders under evidence/android-perf and clips under evidence/clips. On a computer with Python run:

```bash
python3 -m zipfile -c MP01-evidence.zip evidence
```

Attach MP01-evidence.zip here. Include X separately only if safe and authorized. State what was blocked. A bad result is a reason to investigate, never to mark the goal complete. Turn off USB debugging afterward if you no longer need it.

## 9. MP-02 candidate checks · PENDING

Use a build from the MP-02 delivery revision for this section. Record its Git SHA, APK or package SHA-256, OS, device model, backend, route, sample rate, fixture and result for each row. Keep the original MP-01 results separate. The patch and prebuilt APKs above are pinned to bcfa566. No diagnostic patch is required for the following black-box checks.

| Scope | Procedure and expected observations |
|---|---|
| Android playback and focus (1.4.1, 3.3–3.8) | Repeat sections 2–8 on the new build. Start without seeking. Interrupt with a transient navigation prompt, then a call, then unplug headphones. Check gain resumes only an outstanding transient request. Pause during the interruption and verify silence on gain. On a stalled source record first progress or the retry error after about 15 s without PCM or forward progress. Try Play once and record the result. Verify no surprise speaker playback. |
| URI access (3.6, 6.6–6.7) | Use disposable media. Grant audio access and import through MediaStore and a SAF tree with the same official MediaStore mapping. Revoke access to the first route, kill and relaunch, then play from the restored queue. Repeat in reverse order and rescan. Check one library row, same queue position and audible playback via the surviving grant. Deny both, check bounded failure, then restore access and retry. Include a different recording with the same name. Select 400 documents, wait for grants, restart and report the provider's grant limits. |
| Open With and session (3.1, 3.7, 6.6, 24.5) | Open the same fixture with audio/mpeg, application/ogg for Ogg, missing, generic and conflicting MIME hints via a test provider. Compare SAF results. An unrecognized explicit document should give feedback and leave the track alone. Lock the screen, switch rapidly between tagged, untagged and same-title entries. Compare title, artist, album, art, duration, paused seek and action availability with the active track. Check that an old cover disappears. |
| Routing and gain (4.1–4.8) | On Linux test PulseAudio and PipeWire's Pulse server, on Windows and macOS test native routes, on Android use system routing. Change defaults and disconnect/reconnect Bluetooth, wired and USB devices during steady playback and fades. Compare 44.1/48 kHz, mono/stereo, saved volume and both decks. Record glitches, silence, clipping, timing, pitch or unexpected resume. Measure inter-track gaps with a continuous split tone and fades off. An overlap is not evidence of a sample-exact boundary. |
| Display, power and access (10–11, 13–14) | Repeat section 7 with screen off, static art, low power and live effects under comparable battery and thermal conditions. Record elapsed time, battery delta, CPU, memory and frame drops. Rotate during playback and use TalkBack, large text, keyboard Find, artist/album tabs, queue and playlist actions, timed lyrics and output selection where available. Check focus, readable controls and continuous playback across pages. |
| Storage (6–9, 13, 24) | Exercise internal and removable storage, cancellation, app suspension, relaunch, moves and provider loss. Check large-library response at 1k/10k/50k when storage permits. On desktop verify sandbox access to an explicitly shared Studio history and its separate output folder. Publish and remove a completed file with Studio closed, then remove history. Check smart membership, surviving ordinary playlists, private fields absent and unchanged audio. |

Report skipped cases as pending and failures with timestamps and redacted logs. Do not include raw project snapshots, device IDs or private audio.

## MP-03 · YoungLion Local Link

**Physical qualification is pending.** Use two installations built from the same candidate. Record the full Git SHA and SHA-256 of each package, build type, Qt and multimedia backend versions, date, OS/API, device model, transport and result for each direction. Record the app version from About too. Use test profiles with separate stores. Keep private addresses, keys, fingerprints, provider URIs, names and personal tracks out of uploaded evidence.

| Physical pair | Owner → subscriber | Reverse |
| --- | --- | --- |
| CachyOS Plasma on Ethernet and Android phone on Wi-Fi through the same router | Pending | Pending |
| Two Android devices on the same Wi-Fi | Pending | Pending |
| Desktop and Android tablet or TV with keyboard or D-pad | Pending | Pending |

1. On the owner only, prepare two distinct short recordings you may share. For generated fixtures run `ffmpeg -f lavfi -i sine=frequency=440:duration=10 -ar 16000 -ac 1 -map_metadata -1 -fflags +bitexact A.wav` and repeat with 660 Hz for B.wav. Use `sha256sum A.wav B.wav` to record input digests. Use the system picker on Android. Create a saved playlist with A, and keep a different ordinary queue playing on the subscriber. Disconnect the router's WAN if practical. Keep LAN connectivity. Do not configure port forwarding.
2. On fresh profiles check that Local Link is off and local playback works. Observe the selected interface for service-specific mDNS queries and TCP traffic on port 46238. Expect none from the disabled app. Open Settings → Local Link on each device and enable it. Choose the approved LAN address on each, leave port 46238, check **Pair a new device** on both and enable **Receive offers and updates** on the subscriber.
3. On the computer or first phone press **Listen here**, set a public name and enable **Visible on this network**. On the other device press **Find nearby devices**, select the result and press **Connect**. Compare both full fingerprints in the displayed order on both screens. Disconnect once without approving. Confirm no trust or import. Repeat and press **Both fingerprints match** on each device only if both match. Record discovery and enrollment separately.
4. Disconnect, turn visibility off and repeat Listen/Connect without pairing using **Other device IP address** and the same port. Repeat with multicast blocked. Check that a wrong address, guest isolation or a refused firewall or OS permission results in no import. Restore permission and retry. Do not turn off the firewall. Check IPv4 and IPv6 separately where available.
5. Use a track's Local Link action, then repeat with two selected tracks and a saved playlist. Choose audio, review the destination and byte estimate, confirm the copy, then reject once at the receiver. Check no local copy. Retry and approve audio. Edit the original and check the copy remains independent. Repeat with metadata only and optional artwork and lyrics separately denied and allowed.
6. Open the saved playlist's share action, select **Include audio as tag-free WAV** and **Link updates**. On the subscriber select **Auto-download missing audio**. Wait for confirmation. Append B and another A on the owner without sending again. Record the time to the new revision and verify A, B, A in order, one new audio object and no prompt. Check the unrelated queue and current time are undisturbed. Queue the mirror, reorder the owner list, then clear the queue and edit again. Check occurrence continuity and that the cleared queue stays empty.
7. Shut down the owner. Disable networking on the subscriber, quit and reopen it, then play B, seek and play through its end. Capture audible output with timestamps and title. A moving progress bar alone is insufficient. Compare received file size and digest when accessible. A sanitized WAV export may differ from a tagged source. Do not root a device or upload private storage.
8. Restore LAN connectivity. Pause and resume the link, edit offline and reconnect. Interrupt a large transfer mid-file, switch networks, lock and unlock, background and resume, then force-stop and explicitly relaunch Android. Record which transfers resume and when. Expect no activity while force-stopped. Test denied document access, low space on a test volume, retry after space is available, **Download missing** on a separate on-demand link, **Unlink and keep copy**, stopping publication and forgetting a peer during transfer. Verify retained audio, no further automatic changes after unlink and no reconnection after forgetting without fresh pairing.
9. Publish the existing Studio smart playlist from Player. Check an unfinished export is absent, then complete it and verify one automatic download. Record direct Studio publisher interoperability separately with its own build ID if available. Repeat controls in EN, TR and AZ, compact and wide windows, large text, TalkBack, touch, keyboard and D-pad. Check focus, reading order and offscreen actions.
10. For each run record pass, failure or pending per step, sync latency, media bytes, duplicate counts, reconnect time, errors, playback gaps and CPU, frame time and RSS or Android PSS at idle, during transfer and after 100 detail open/close cycles. Attach redacted evidence and exact reproduction steps for failures. Do not substitute loopback results for LAN discovery or a package build for phone playback.

### MP-03 local candidate record

The candidate source is `9e81dd9e27517a759fb765293281407a4bd74903` on the local main branch, based on `5ddb83e`. The last production code change was `dde74c9`. The later changes through this candidate add documentation and tests. No release or tag was made.

| Environment | Fixture and result |
| --- | --- |
| Linux, Qt 6.8.2, FFmpeg 7.1.5, software Qt Quick, PulseAudio null sinks | `local-link-lan` ran two real processes in separate Linux network namespaces with a virtual Ethernet pair. Both IPv4 and IPv6 discovered the listener through mDNS, paired, transferred the original and newly added WAVs (640,088 bytes total per protocol), preserved a duplicate and reopened verified local audio after sender exit. The child decoder required nonzero samples. Manual numeric TCP connection was separately exercised on loopback. |
| Linux, independent publisher fixture | `local-link-publisher` and `local-link-copy-retry` passed against the [portable fixture](tests/local-link-studio-v1.json). The latter received the same copy ID twice and rejected later changes while preserving one editable playlist. A live Studio application was not used. |
| Android arm64-v8a, API 35, Qt 6.8.3, NDK 26.1.10909125, Java 17 | Debug APK SHA-256 `38fb1e88ebc304a89d9b35134b03addf08d125916ededf9ceccbc13ea2f49972`. The build, APK Signature Scheme v2 verification, launcher inspection and `python3 tests/link-apk.py <apk> arm64-v8a` passed. The package contains the Qt OpenSSL backend and both native TLS libraries. The manifest declares multicast access with Wi-Fi hardware optional. No installation or physical playback is claimed. |

Use fresh test devices or profiles. The debug APK uses the normal app ID with a development signature. Do not uninstall a personal installation to resolve a signature conflict, since doing so may remove its data. A different build or signature needs its own evidence. Physical results above remain pending.

The final local candidate ran all 43 Linux CTest cases in 95.88 seconds with zero failures and zero skips using `ctest --test-dir build -j1 --output-on-failure`. The prior 36-case run timed out in `linux-media-controls` after 20 seconds. With the local test audio service running, that case passed in 5.01 seconds in the 43-case run. Additional offscreen `theme-ui` runs passed in Turkish and Azerbaijani. Remote CI and physical device qualification are separate from these results.

## MP-12 · HTTPS interruption checks · PENDING

Use a build containing MP-12. Record the revision, device, OS, audio route and elapsed times. Use trusted test streams you control. Omit URLs, headers, credentials and private audio from evidence.

1. Play a seekable HTTPS recording with a duplicate queue entry. After 10 seconds, interrupt the response once at the server and restore it. Record the selected row, last position, retry count and first audible position after recovery. Verify the same occurrence continues without touching the seek bar.
2. Repeat with a live broadcast. Check that seeking stays disabled and audio returns at the live point. During separate interruptions use Stop from media controls, Pause in the app and a temporary focus loss. Check for unexpected playback while stopped, paused or without focus.
3. Keep the endpoint unavailable with HTTP 503 for both GET and HEAD. Expect two retries and a stop. Check a denied endpoint (401 or 403) for immediate failure without a retry loop. Restore access and press Play once. Record actual output separately from elapsed time.

## MP-13 · Android playback speed · PENDING

Record build revision, device class, OS, route and provider. Use a disposable recording at least a minute long. Keep private names, URLs and audio out of the report.

1. For MediaStore and a permitted document, select 0.5×, 1× and 2× under Settings → Playback. Compare ten seconds on a stopwatch with about five, ten and twenty seconds of track progress. Record audible pitch, gaps and the lock screen position separately.
2. Pause, change speed and check that audio stays paused. Resume, seek and compare app and media controls. Interrupt focus and check the clock while paused and after gain. Confirm restart remembers the preference without autoplay.
3. Try manual Next and natural advance with a crossfade. Change speed during the overlap and listen for inconsistent deck speeds. Check that a trusted HTTPS stream shows fixed normal speed and the next local track returns to your setting. Repeat with D-pad input on TV.
