# MP-15 · Navigate actual shuffle history

Qualify roadmap 5.2 and issue #4 against 7259859. Keep the host's shuffle cycle policy, queue identities, settings and sequential navigation intact.

- Exercise deterministic shuffle sequences, the 1,024-selection bound, backward and forward traversal, repeated visits, duplicate URLs, moves and deleted history. Ensure the cursor can always reach surviving distinct turns in order.
- Verify Previous restarts seekable playback above three seconds and otherwise follows actual history, including after natural completion. A cancelled manual transition must not consume a turn. Preserve paused intent.
- Reproduce failures before fixing them. Check decoded progress, desktop output, bundled controls and MPRIS separately. Run focused tests, full local CTest, documentation checks and applicable GitHub CI.
- Update user and developer guidance and preserve measured evidence outside this file. Keep physical device checks separate. Follow RULES.md for delivery and verified reset.
