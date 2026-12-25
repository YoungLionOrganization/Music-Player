# Visualizer-first player

Keep the visualizer on the main stage. Use AIMP's separation of playlist and visualization, Spotify's transport-level queue and expanding compact player, and Apple Music's toggleable queue and contextual track actions.

- [AIMP layout](https://aimp.ru/blogs/?p=1000)
- [Spotify Now Playing](https://support.spotify.com/sm-en/article/now-playing/)
- [Spotify queue](https://support.spotify.com/au/article/play-queue/)
- [Apple Music queue](https://support.apple.com/en-bh/guide/music/musb1e6d1c76/mac)

## Delivery sequence

1. Capture an open selector in each theme and the bundled visualization with the current shell. Audit selectors, menus, dialogs, volume, tooltips and mini player. Ship the playlist selector first, then apply raised surfaces and semantic focus, selection, text and icon colors throughout. Keep platform pickers native where available.
2. Move the effect picker into the stage header beside full screen. Save effect IDs, start with Spectrum and Waveform, then show plugin effects. Recover to Spectrum if a chosen plugin disappears or fails. Restore the previous window state when leaving full screen. Preserve playback and queue state when switching effects.
3. Add a transport queue toggle that returns to the previous panel, and open settings from the header. Preserve the browser view when closing settings. At widths under 820 logical pixels, browsing leaves a compact player whose title reopens the stage. Keep the full transport on the stage.
4. Connect keyboard and remote navigation across the header, stage, browser and transport. Restore focus when closing a menu. Keep touch targets at least 48 logical pixels where applicable, normal text contrast at 4.5:1 and active control boundaries and focus indicators at 3:1. Use 120–180 ms transitions and honor Reduce motion.

## Ownership

The integrating engineer owns shell integration and focused commits. The theme agent uses local Qwen Coder for popup review. The layout agent uses local Qwen OpenCode for size and rotation review. The visualizer agent owns effect identity and failure recovery. The independent verifier uses local MiMo OpenCode for test scenarios and checks results in the running application.

## Acceptance

- Check 320 × 440, 390 × 844, 819 and 820 logical pixels wide, 1280 × 800 and 1920 × 1080. Include long titles, large text, long effect lists and both themes.
- With keyboard or remote, open audio, play, switch effects, visit the queue and return. Compare selection with keyboard focus. Test Back and Escape first with an open popup, then in full screen. Check touch, rotation, and reduced motion.
- Exercise built-in effects, a bundled plugin, a broken plugin and plugin removal, plus the effect preference after relaunch. Compare playback position, track and queue before and after.
- Run plugin-startup and Linux media control tests. Record desktop, emulator and physical-device results according to the environment used.

## Verification record

- Linux desktop with Qt: checked both themes, focus versus selection, Escape and Enter, the queue toggle, settings return, repeat launch, bundled radial visualization, removed and broken effect fallback, and the six target dimensions. Tested TV-style directional and Select input with synthetic keys. The final desktop build passed both repository tests.
- Android phone emulator: installed the x86_64 debug APK. Opened an untagged WAV with the native picker, confirmed playback and its provider filename, switched to Waveform, and checked the two-step Back behavior in full screen. Switched to the queue, rotated into landscape, and confirmed the selected section and track remained visible. Confirmed the compact track button returns to the stage.
- Physical phone, tablet and TV testing remains open. The emulator and synthetic remote input cover the interaction paths described above.

## Decoded display workload

Player keeps collecting the scope and waterfall from decoded PCM. Waveform and spectrum publication share a 33 ms desktop or 50 ms Android base interval. Three consecutive publications costing at least 4 ms increase the interval by one step, up to three times the base. Thirty consecutive publications under 2 ms restore a step. This measures CPU preparation only. It does not estimate GPU frame time. Low-power or inactive analysis clears scratch storage and resets the budget.
