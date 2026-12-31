# MP-14 · Keep shuffle cycles stable across queue edits

Qualify roadmap 5.1 and issue #3 against main at 3eddeb8. Reuse the existing session IDs and shuffle history. Preserve sequential navigation, saved playlists, transport intent and settings.

- Use deterministic seeded tests to prove that each eligible occurrence, including duplicate URLs, gets one turn per cycle across insertion, removal, reorder and repeat boundaries. Verify explicit resets and speculative selection.
- Removing the active occurrence or its linked group must use the surviving shuffle order. Do not replay a visited row while unvisited entries remain. Exhaustion with Repeat off must stop playback. Repeat all starts a new cycle and Repeat one still applies to natural completion.
- Verify automatic and manual navigation, paused edits, progress and decoded output with playable fixtures. Exercise the existing desktop media controls and run full local CTest, roadmap checks and relevant remote CI.
- Update user and developer guidance and record measured results outside this file. Keep physical device qualification separate. Follow RULES.md for delivery and verified reset.
