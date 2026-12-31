# MP-06 · Bound the playback inactivity deadline

Based on `cccaf4d`. Implement and verify the software portion of [roadmap 1.4.1](ROADMAP.md#1-playback-continuity-and-host-ownership-p0) under the [playback contract](ARCHITECTURE.md#L64-L70).

1. Reproduce an unresponsive source on loopback. Exercise the real 15-second deadline after focus without injecting a timeout signal. Repeated Play requests must not postpone the deadline. Valid decoded audio or advancing position may refresh it.
2. Preserve the queue and current occurrence on timeout, release playback intent and allow an explicit retry of the same entry without a corrective seek. Verify playback progress on retry and no surprise playback from late data. Cover cancellation on pause, interruption, stop and selection changes.
3. Run targeted regressions and the full local suite, then verify the desktop and Android CI matrix on the delivery revision. Preserve prior tests, manual records and hardware gaps. Record evidence outside this file. Physical Android timing and issue #67 remain open pending real device results.
4. Follow RULES.md for delivery, reset and verification on main. Stop after MP-06.
