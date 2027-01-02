# MP-28 · Protect playback from unusable local preloads

Qualify desktop roadmap 4.5.1 under 4.5 (#87) on b54a796. Keep slow providers, physical Android, acoustic checks and other deck callback cases open.

- Reproduce #87 with generated recordings. Compare Off, Fade, Crossfade and Mix with missing, corrupt, permission-denied (where enforceable) and audio-less local successors. Keep the active occurrence, gain and tail until natural end. Never promote a decoder solely on video progress.
- Stop on the failed occurrence once, without repeated automatic attempts or silent skipping. Test explicit manual navigation separately, including recovery to a playable successor. Preserve valid transitions and audio with artwork.
- Verify identity, progress and software output using the bundled shell and media controls without corrective seeks. Run focused regressions, full desktop CTest, documentation checks and exact-revision CI. Preserve evidence, reset and verify under RULES.md.
