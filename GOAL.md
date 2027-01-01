# MP-16 · Preserve queue occurrence identity

Qualify roadmap 5.3 against f8fab3e. Keep session IDs unique per occurrence even when several queue entries share a URL or the same playlist is linked twice.

- Reproduce duplicate moves and deletions. Apply successful positional playlist edits to each linked group. Preserve the active ID, decoder generation, transport intent and advancing audio when the occurrence survives. Retire an actually deleted occurrence and reject stale seeks.
- Cover row and group moves, unlink, duplicate insertion, removal and queue replacement. Preserve shuffle, failed edits, snapshot refreshes and existing persistence and plugin contracts.
- Exercise playable fixtures, bundled controls and desktop media controls. Verify manual and automatic playback, position and output. Run focused regressions, full local CTest, roadmap checks and remote CI.
- Update relevant guidance and record evidence outside this file. Keep physical qualification separate. Deliver and verify the reset under RULES.md.
