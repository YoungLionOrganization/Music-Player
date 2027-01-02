# MP-34 · Detect stereo output regressions

Implement roadmap 4.8.1 under 4.8 on 061aaae. The Linux routing check measures downmixed RMS. Add independent channel checks for deterministic software playback. Keep all previous routing assertions and leave physical qualification and the cause of MP-33 silences open.

- Use generated stereo WAVs and isolated PulseAudio monitors at 44.1 and 48 kHz. Check the expected tone in each channel, signal level, full-scale samples and continuous zero runs of at least 10 ms in fixed steady playback windows.
- Demonstrate rejection of a missing, exchanged or duplicated channel, saturation, a short read and an injected dropout. Accept clean tones at both rates. Quantify zero runs in the retained MP-33 capture separately from these fixtures.
- Exercise automatic and manual changes, check entry identity and progress without corrective seeks, and verify the bundled UI and media controls. Run targeted tests, full desktop CTest, documentation checks and exact-revision CI. Record measurements, limitations and the reproduction command before the RULES.md reset.
