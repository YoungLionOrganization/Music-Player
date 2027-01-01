# MP-25 · Bound gain recovery after an interrupted transition

Qualify the software gain controls in roadmap 4.3.1 under 4.3 (#89) on f6a5ab7. Keep device listening, crackle and underrun qualification open under 4.2 and 4.3.2.

- Reproduce interruptions with decoded local audio and both Qt outputs. Check smooth endpoints, attenuation before increases, correlated headroom and exact final gains across Fade, Crossfade and Mix.
- Test rapid Next, Previous, seek, disabling transitions, pause, stop and focus loss. While playing, cancellation must not boost the surviving deck immediately. Limit recovery increases to 10% of the selected master per tick even if volume is reapplied. Apply mute and reductions immediately. Preserve user intent, entry identity and master volume.
- Exercise manual and automatic playback, the bundled shell and media controls. Verify progress and software monitor output without corrective seeks. Keep all audio fixtures synthetic and isolated.
- Run focused and full desktop regressions, documentation checks and exact-revision CI. Record results outside this file, then reset and verify under RULES.md.
