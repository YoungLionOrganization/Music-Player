# MP-12 · Recover interrupted HTTP(S) streams

Implement the host playback policy for roadmap 1.8 and issue #7 on main from e78208a.
Keep the existing queue, focus, startup deadline, local media and transition contracts.

- Reopen the same entry after a transient network interruption. Show retry status and enforce two automatic retries with exponential delays of one and two seconds per playback attempt.
- Stop on permanent errors (including authentication failures) or exhaustion. Allow explicit Play to try again.
- Cancel pending recovery on Stop, Pause, focus interruption or entry change. Preserve a valid seekable resume point and never seek a live, non-seekable source.
- Exercise disconnect and recovery, timing, cancellation, permanent failure, progress and output using a loopback server and playable fixtures. Run playback regressions, full local CTest, roadmap checks and applicable remote CI.
- Document behavior and observed evidence outside this file. Keep physical device and provider qualification separate. Follow RULES.md for delivery and verified reset.
