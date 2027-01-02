# MP-32 · Remember playback volume across mute and restart

Qualify roadmap 4.7.1 under 4.7 on 6230a19. Limit the change to application mute, volume restoration and desktop software verification. Leave physical output loss and native device recovery open.

- Add a localized Mute and Unmute action in the bundled playback menu for wide and compact layouts. Keep one host-owned master volume. Zero from the slider or media controls also mutes. A positive value replaces the remembered level.
- Preserve the latest positive level across repeated zero writes and restart, including deferred queue checkpoints. Restore muted sessions without autoplay. Unmute only on explicit action, using the existing default when no valid level is available.
- Verify both decks during automatic and manual playback, entry identity, position, no unintended resume, the bundled shell, MPRIS and isolated software output across route changes. Run focused tests, full desktop CTest, localization and document checks, exact-revision CI and the RULES.md completion protocol.
