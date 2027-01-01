# MP-24 · Verify Linux output switching and hot plug

Qualify roadmap 4.1.1 under 4.1 (#5) on 1a93519. Cover Qt on Linux with an isolated PulseAudio server. Keep PipeWire, physical hardware and native platform qualification open.

- Reproduce current behavior with real audioOutputsChanged notifications on 44.1 and 48 kHz virtual sinks. Apply one route to both decks before notifying observers. Keep selection by ID across list changes. Follow system default changes while playing and during overlap.
- Remember an explicit Linux choice only when the same device is available. Test process restart, disappearance, fallback, reconnect and returning to system routing. Preserve mobile system routing and existing settings.
- Verify actual software output, selection identity, position, pause and gain during switches. Exercise the bundled selector, manual and automatic media controls without corrective seeks. Keep the test server isolated from user routes.
- Run focused regressions, full desktop CTest, documentation checks and exact-revision CI. Preserve evidence, reset and verify under RULES.md.
