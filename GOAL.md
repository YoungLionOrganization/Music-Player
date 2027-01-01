# MP-22 · Bound large queue persistence

Complete roadmap 5.7.3 on 255aaa4 and verify the 5.7 parent against MP-20 and MP-21. Keep the existing settings format and restore semantics. Leave interrupted-write recovery and migration (5.8), physical output and Android lifecycle qualification open.

- Reproduce inline serialization. Coalesce bursts and move large automatic queue checkpoints off the GUI thread with at most one active write and one latest pending state. Preserve duplicate order, linked and empty groups, selection and offset.
- Test explicit save, clear during pending work, shutdown with superseded writes and a fresh process restoring the latest snapshot without autoplay. Preserve small queue and plugin behavior.
- Measure event gaps, checkpoint latency and storage for at least 12,000 rows. Check decoded playback, the bundled UI and manual and automatic desktop media control paths with software output and no corrective seek.
- Run affected regressions, full local CTest, documentation checks and exact-revision CI. Record evidence outside this file, then verify reset and CI under RULES.md.
