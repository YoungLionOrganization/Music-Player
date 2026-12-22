# MP-01 · Make Android playback and track changes reliable

**Status** — Active

Follow AGENT.md as well. Trace user intent from C++ queue entry through deck, Android focus and actual output. Preserve the 0:00 failure case across sessions. This assignment ends here, before any LeoRadar work.

## Required outcomes

1. **Start playback without seeking.** Reproduce [#67](https://github.com/YoungLionOrganization/Music-Player/issues/67) with the affected MP3 or a confirmed equivalent. Capture source type, APK revision, device, backend state, audio focus and first advancing position. Verify audible cold start, pause/resume, retry after failure and restored position (#68, #69, #73) on physical Android. Include MediaStore and SAF playback. A manual seek is not a fix.
2. **Keep transport coherent.** Test manual Next/Previous and automatic end-of-track separately. Cover paused intent, focus handoff, fast skips, stale seek, repeat-one/all, queue end and non-seekable media (#80–#82, #84–#86, #88). Assert one intended entry, correct controls and no unintended restart.
3. **Verify transition failures and recovery.** Cover failed preload, interrupted fades, persisted index and late appends (#87, #89–#91). Test with transitions enabled and disabled. Check decoded audio and actual output for truncation, silence, overlap and gain jumps.
4. **Bound metadata work.** Load rich tags, lyrics and art only for the playing track or explicitly opened details. Release stale payloads on switch/close and reject late callbacks. Measure a large-library import and repeated switches. Verify read-only Resonance Studio discovery, deduplicated completed tracks and unchanged queue/playlist identity with Studio absent or stopped.

## Completion

Deliver on main with regression tests, Android device evidence and a desktop playback smoke test. Exclude Local Link and new visualizers. Finish this Codex goal and report the reset before the owner starts LR-01 separately.

Follow [RULES.md](RULES.md) for evidence, interruption and reset. Only the listed outcomes are in scope. [ROADMAP.md](ROADMAP.md) supplies the detailed contracts.
