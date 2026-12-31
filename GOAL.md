# MP-08 · Qualify local audio formats

Base `35f60e8`. Verify [roadmap 1.5](ARCHITECTURE.md#L84-L86) on Linux with Qt Multimedia's FFmpeg backend.

1. Generate temporary three-second WAV, FLAC, MP3, Ogg Vorbis and AAC/M4A tones. Exercise the host Player and report any missing encoder or decoder explicitly. Keep media and private paths out of the repository.
2. Include the decoded rate and channel count in the opt-in first PCM trace. Verify each fixture's actual PCM format, duration within 150 ms, seekability, forward progress before and after a paused seek to 1500 ms, and absence of decoder errors. Verify a malformed fixture fails without claiming playback.
3. Run the format regressions, existing transport checks and full local suite. Record the tested revision, commands, results and platform limits in the roadmap. Keep physical Android acceptance and #67 open.
4. Verify delivery and CI on main. Follow RULES.md through a verified reset and stop after MP-08.
