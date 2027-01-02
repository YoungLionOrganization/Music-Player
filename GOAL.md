# MP-33 · Preserve replay at early overlap end

Address roadmap 4.5.2.2.4 under 4.5.2.2 on 5c7b8e9. Limit this change to transport commands received while retiring an early natural end. Leave slow providers, other delayed decoder callbacks and physical routing under 4.5.2.2.2.

- When a controller reselects the ending occurrence or pauses and immediately resumes during retirement, keep that occurrence and its generation playing from the start. Verify progress without a corrective seek. An unopposed end still advances exactly once.
- Exercise Fade, Crossfade and Mix with real short WAV playback. Preserve Pause, Next and selection of another occurrence. Check UI and media controls, automatic and manual navigation, entry identity and software output.
- Run focused regressions, full desktop CTest, roadmap checks and exact-revision remote CI. Preserve measurements, update the architecture and roadmap and follow RULES.md for delivery and reset.
