# MP-19 · Qualify repeat, next, previous and seek

Qualify roadmap 5.6 on top of 5dc81e6. Keep automatic end and explicit navigation in the host Player. Recheck the software paths behind #82, #84, #86 and #88. Leave physical controls and device acceptance open.

- Exercise empty, single and duplicate queues with repeat off, all and one. Confirm manual skips, automatic completion and a late append during repeat preparation select the intended occurrence exactly once.
- During a pending manual fade, distinguish a repeated Previous from a reversal. Respect queue and shuffle history boundaries. Stop and stale seeks must not activate a retired selection.
- Verify paused and terminal navigation, the 3-second restart boundary, seekable and live sources, and capability flags. Exercise the bundled UI and MPRIS. Measure decoded progress and desktop output without a corrective seek.
- Reproduce defects before fixing them. Add focused tests, run full local CTest and documentation checks, and verify remote CI. Preserve evidence outside this file and follow RULES.md for the verified reset.
