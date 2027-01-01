# MP-21 · Bound large queue construction

Qualify roadmap 5.7.2 on top of 579712f. Target bulk selections from Add files to queue and indexed playback lookups. Preserve synchronous plugin calls, explicit snapshots and playback semantics. Leave background persistence (5.7.3), provider qualification and physical audio open.

- Reproduce inline selection work. Prepare large file selections off the GUI thread with one outstanding job, cooperative cancellation and atomic publication. Preserve supported order and duplicates. Clear, replacement, cancellation and shutdown must not publish stale work. Preserve intervening edits and transport intent.
- Index occurrence and first URL lookup. Test moves, removals, group and playlist changes, shuffle, duplicates, replacement and clear.
- Measure dispatch, event delays, memory, application and decoded playback for at least 12,000 rows. Exercise the bundled UI, cancellation and desktop media controls. Check actual software output without corrective seeking.
- Run focused regressions, full local CTest and documentation checks. Preserve results outside this file and verify delivery, remote CI and reset under RULES.md.
