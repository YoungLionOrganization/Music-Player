# MP-35 · Preserve the playing entry when a failed skip is superseded

Address roadmap 4.5.2.2.5 under 4.5.2.2 and the handoff contract in 4.5.2.1 on 7184160. Limit the change to commands received while retiring a failed preparation. Leave slow providers, other delayed callbacks and physical output open under 4.5.2.2.2.

- When a controller reselects the playing occurrence during either retirement notification, keep the entry, generation and advancing position. Prevent stale fallback to the missing destination. Check manual Next and direct selection across Fade, Crossfade and Mix.
- Preserve unopposed manual failure and automatic playback through natural end, along with Pause, Stop, Clear, seek and selection of a different entry. Verify the bundled UI, media controls and software output without a corrective seek.
- Run focused regressions, full desktop CTest, roadmap checks and exact-revision CI. Preserve measurements outside this file and follow RULES.md for delivery and reset.
