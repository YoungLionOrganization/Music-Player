# MP-18 · Validate clearing the queue

Qualify roadmap 5.5 against 9a3a9aa. Clear only the temporary queue and its subscriptions. Preserve the library, saved playlists, audio files and user preferences.

- Verify the bundled Clear queue action and host command during playback, manual and automatic transitions, paused or pending focus and empty linked groups. Retire both decks, selection and pending transport work. Late controls must not revive cleared state or affect a later selection.
- Persist an empty queue, groups, index and position immediately, including when unsupported saved entries were filtered out. Check repeated clears and a fresh process. Verify playback can start again after an explicit new selection.
- Reproduce defects before fixing them. Add focused regressions and exercise desktop media controls, decoded progress and output. Run full local CTest, documentation checks and applicable remote CI.
- Update usage and developer guidance. Record measured evidence outside this file, separate physical checks and follow RULES.md for delivery and verified reset.
