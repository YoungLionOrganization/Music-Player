# MP-26 · Re-evaluate automatic transitions after queue edits

Qualify roadmap 4.6.1 under 4.6 (#91) on 02125d2. Keep the remaining settings and Android provider checks open.

- Compare appending, moving and removing local queue entries before and during the transition window. Test Fade, Crossfade and Mix. When the active occurrence survives, preserve its decoder and prepare the current eligible successor if at least 250 ms of playback time remain.
- Reproduce the current behavior first. Never repeat a failed speculative load on every position update. Allow a replacement occurrence to blend. Advance once, fall back to direct playback below the minimum, and preserve explicit transport commands, repeat and shuffle behavior.
- Test automatic and manual paths through the player, bundled shell and media controls. Check entry identity, position and software output without corrective seeks using isolated generated tones. Leave physical listening checks open.
- Run focused regressions, full desktop CTest, documentation checks and exact-revision CI. Preserve evidence, reset and verify under RULES.md.
