# MP-30 · Prevent a second advance at overlap end

Qualify roadmap 4.5.2.2.1 under 4.5.2.2 on 4fdcce5. Limit this assignment to natural end of the active track during a desktop transition. Keep delayed starts, provider delays, route changes and physical tests open.

- Reproduce an incoming recording ending before the overlap finishes. A controller issuing Next or selecting an occurrence during transition retirement must keep that selection. The old end handler must not advance again, including with duplicate URLs.
- Exercise real decoded recordings in Fade, Crossfade and Mix. Verify generation, entry identity, playback progress, ordinary end without intervention and a pause or stop during retirement.
- Verify the bundled shell and media controls with isolated software audio output, without a corrective seek. Run targeted regressions, full desktop CTest, document checks and exact-revision CI. Record evidence and follow RULES.md for reset and verification.
